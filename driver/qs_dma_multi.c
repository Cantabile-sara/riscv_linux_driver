#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/spinlock.h>
#include <linux/list.h>
#include <linux/timer.h>
#include <linux/jiffies.h>
#include "qs_dma_multi.h"

/* ============================================================================
 * 队列管理实现
 *
 * 核心思路：
 * 1. 用户提交请求到全局队列
 * 2. 工作线程从全局队列取出请求，分配给合适的引擎
 * 3. 引擎处理完成后，通过中断通知驱动
 * 4. 驱动更新请求状态，继续处理下一个请求
 * ============================================================================ */

/* ============================================================================
 * 辅助函数：获取引擎的当前队列深度
 *
 * 为什么需要这个？
 * - 用于负载均衡决策
 * - 选择队列最短的引擎可以降低延迟
 * ============================================================================ */
static int qs_dma_get_queue_depth(struct qs_dma_engine *engine)
{
	int depth = 0;
	struct qs_dma_request *req;
	unsigned long flags;

	spin_lock_irqsave(&engine->queue_lock, flags);
	list_for_each_entry(req, &engine->pending_queue, node) {
		depth++;
	}
	spin_unlock_irqrestore(&engine->queue_lock, flags);

	return depth;
}

/* ============================================================================
 * 负载均衡：选择合适的引擎
 *
 * 三种策略：
 * 1. ROUND_ROBIN：轮流分配，简单公平
 * 2. QUEUE_DEPTH：选择队列最短的，降低延迟
 * 3. THROUGHPUT：选择吞吐量最高的，提高总体性能
 *
 * 为什么要有多种策略？
 * - 不同的应用场景需要不同的优化目标
 * - ROUND_ROBIN：公平性最好，但可能不是最优
 * - QUEUE_DEPTH：延迟最低，适合实时应用
 * - THROUGHPUT：总体吞吐量最高，适合批处理
 * ============================================================================ */
int qs_dma_select_engine(struct qs_dma_controller *ctrl,
                         enum qs_dma_lb_strategy strategy)
{
	int i, selected = 0;
	int min_depth, max_throughput;
	struct qs_dma_engine *engine;

	if (ctrl->num_engines <= 0)
		return -EINVAL;

	switch (strategy) {
	case QS_DMA_LB_ROUND_ROBIN:
		/* 轮流分配 */
		selected = ctrl->next_engine_idx;
		ctrl->next_engine_idx = (ctrl->next_engine_idx + 1) % ctrl->num_engines;
		break;

	case QS_DMA_LB_QUEUE_DEPTH:
		/* 选择队列最短的引擎 */
		min_depth = INT_MAX;
		for (i = 0; i < ctrl->num_engines; i++) {
			int depth = qs_dma_get_queue_depth(&ctrl->engines[i]);
			if (depth < min_depth) {
				min_depth = depth;
				selected = i;
			}
		}
		break;

	case QS_DMA_LB_THROUGHPUT:
		/* 选择吞吐量最高的引擎 */
		max_throughput = 0;
		for (i = 0; i < ctrl->num_engines; i++) {
			engine = &ctrl->engines[i];
			if (engine->stats.total_requests > max_throughput) {
				max_throughput = engine->stats.total_requests;
				selected = i;
			}
		}
		break;

	default:
		return -EINVAL;
	}

	return selected;
}

/* ============================================================================
 * 将请求添加到引擎的队列
 *
 * 为什么要单独提取这个函数？
 * - 代码复用
 * - 便于测试
 * - 便于添加队列满的处理逻辑
 * ============================================================================ */
static int qs_dma_enqueue_to_engine(struct qs_dma_engine *engine,
                                    struct qs_dma_request *req)
{
	unsigned long flags;
	int queue_depth;

	spin_lock_irqsave(&engine->queue_lock, flags);

	/* 检查队列是否满 */
	queue_depth = 0;
	struct qs_dma_request *tmp;
	list_for_each_entry(tmp, &engine->pending_queue, node) {
		queue_depth++;
	}

	if (queue_depth >= MAX_PENDING_REQUESTS) {
		spin_unlock_irqrestore(&engine->queue_lock, flags);
		pr_warn("qs_dma: engine %d queue full\n", engine->id);
		return -EBUSY;
	}

	/* 添加到队列 */
	req->engine_id = engine->id;
	req->status = QS_DMA_REQ_PENDING;
	req->submit_time_ns = ktime_get_ns();
	list_add_tail(&req->node, &engine->pending_queue);

	spin_unlock_irqrestore(&engine->queue_lock, flags);

	pr_debug("qs_dma: request enqueued to engine %d (queue_depth=%d)\n",
	         engine->id, queue_depth + 1);

	return 0;
}

/* ============================================================================
 * 提交请求到控制器
 *
 * 流程：
 * 1. 选择合适的引擎（负载均衡）
 * 2. 将请求添加到该引擎的队列
 * 3. 如果引擎空闲，立即启动请求
 * 4. 否则等待前面的请求完成
 *
 * 为什么要这样设计？
 * - 异步处理，不阻塞用户
 * - 充分利用多个引擎的并行能力
 * ============================================================================ */
int qs_dma_submit_request(struct qs_dma_controller *ctrl,
                          struct qs_dma_request *req)
{
	int engine_id;
	struct qs_dma_engine *engine;
	int ret;

	if (!ctrl || !req)
		return -EINVAL;

	/* 选择引擎（使用 QUEUE_DEPTH 策略，降低延迟） */
	engine_id = qs_dma_select_engine(ctrl, QS_DMA_LB_QUEUE_DEPTH);
	if (engine_id < 0)
		return engine_id;

	engine = &ctrl->engines[engine_id];

	/* 添加到队列 */
	ret = qs_dma_enqueue_to_engine(engine, req);
	if (ret)
		return ret;

	/* 更新全局统计 */
	atomic_inc(&ctrl->active_requests);
	ctrl->global_stats.total_requests_submitted++;

	pr_debug("qs_dma: request submitted to engine %d\n", engine_id);

	return 0;
}

/* ============================================================================
 * 从引擎队列取出下一个请求
 *
 * 为什么要单独提取这个函数？
 * - 中断处理函数需要调用
 * - 便于测试
 * ============================================================================ */
static struct qs_dma_request *qs_dma_dequeue_from_engine(
	struct qs_dma_engine *engine)
{
	struct qs_dma_request *req;
	unsigned long flags;

	spin_lock_irqsave(&engine->queue_lock, flags);

	if (list_empty(&engine->pending_queue)) {
		spin_unlock_irqrestore(&engine->queue_lock, flags);
		return NULL;
	}

	req = list_first_entry(&engine->pending_queue, struct qs_dma_request, node);
	list_del(&req->node);

	spin_unlock_irqrestore(&engine->queue_lock, flags);

	return req;
}

/* ============================================================================
 * 启动引擎处理请求
 *
 * 这个函数会被两个地方调用：
 * 1. 用户提交请求时（如果引擎空闲）
 * 2. 中断处理函数中（前一个请求完成后）
 *
 * 为什么要单独提取这个函数？
 * - 避免代码重复
 * - 便于添加错误处理和日志
 * ============================================================================ */
static int qs_dma_start_engine(struct qs_dma_engine *engine,
                               struct qs_dma_request *req)
{
	if (!engine || !req)
		return -EINVAL;

	/* 这里只是记录请求，实际的硬件操作在驱动中完成 */
	engine->current_req = req;
	req->status = QS_DMA_REQ_RUNNING;
	req->start_time_ns = ktime_get_ns();
	engine->in_flight = true;
	engine->last_activity_ns = ktime_get_ns();

	pr_debug("qs_dma: engine %d started request (src=0x%llx, dst=0x%llx, len=%u)\n",
	         engine->id, req->user_req.src, req->user_req.dst, req->user_req.len);

	return 0;
}

/* ============================================================================
 * 完成请求处理
 *
 * 这个函数在中断处理函数中调用，用于：
 * 1. 更新请求状态
 * 2. 更新性能统计
 * 3. 启动下一个请求
 *
 * 为什么要单独提取这个函数？
 * - 中断处理函数会调用
 * - 便于测试和调试
 * ============================================================================ */
void qs_dma_complete_request(struct qs_dma_engine *engine,
                             struct qs_dma_request *req,
                             int result, u32 hw_status)
{
	u64 latency_us;

	if (!engine || !req)
		return;

	/* 记录完成时间 */
	req->complete_time_ns = ktime_get_ns();
	req->result = result;
	req->hw_status = hw_status;

	if (result == 0) {
		req->status = QS_DMA_REQ_COMPLETED;
	} else {
		req->status = QS_DMA_REQ_FAILED;
	}

	/* 计算延迟 */
	latency_us = (req->complete_time_ns - req->submit_time_ns) / 1000;

	/* 更新引擎统计 */
	engine->stats.total_requests++;
	engine->stats.total_bytes += req->user_req.len;

	if (result == 0) {
		/* 成功 */
		if (latency_us < engine->stats.min_latency_us || engine->stats.min_latency_us == 0)
			engine->stats.min_latency_us = latency_us;
		if (latency_us > engine->stats.max_latency_us)
			engine->stats.max_latency_us = latency_us;
		engine->stats.sum_latency_us += latency_us;
	} else {
		/* 失败 */
		engine->stats.total_errors++;
		if (result == -ETIMEDOUT)
			engine->stats.total_timeouts++;
	}

	engine->in_flight = false;
	engine->last_activity_ns = ktime_get_ns();

	pr_debug("qs_dma: engine %d completed request (latency=%llu us, result=%d)\n",
	         engine->id, latency_us, result);
}

/* ============================================================================
 * 初始化控制器
 * ============================================================================ */
int qs_dma_controller_init(struct qs_dma_controller *ctrl, int num_engines)
{
	int i;

	if (!ctrl || num_engines <= 0 || num_engines > MAX_DMA_ENGINES)
		return -EINVAL;

	memset(ctrl, 0, sizeof(*ctrl));

	ctrl->num_engines = num_engines;
	ctrl->next_engine_idx = 0;
	ctrl->deadlock_check_interval_ms = 5000;

	/* 初始化全局队列 */
	INIT_LIST_HEAD(&ctrl->global_queue);
	spin_lock_init(&ctrl->global_queue_lock);
	mutex_init(&ctrl->global_lock);
	atomic_set(&ctrl->active_requests, 0);

	/* 初始化每个引擎 */
	for (i = 0; i < num_engines; i++) {
		struct qs_dma_engine *engine = &ctrl->engines[i];

		engine->id = i;
		INIT_LIST_HEAD(&engine->pending_queue);
		spin_lock_init(&engine->queue_lock);
		init_completion(&engine->done);
		engine->in_flight = false;
		memset(&engine->stats, 0, sizeof(engine->stats));
	}

	/* 初始化访问控制 */
	spin_lock_init(&ctrl->access_ctrl.lock);
	ctrl->access_ctrl.audit_idx = 0;

	pr_info("qs_dma: controller initialized with %d engines\n", num_engines);

	return 0;
}

/* ============================================================================
 * 清理控制器
 * ============================================================================ */
void qs_dma_controller_cleanup(struct qs_dma_controller *ctrl)
{
	int i;
	struct qs_dma_request *req, *tmp;

	if (!ctrl)
		return;

	/* 清理每个引擎的队列 */
	for (i = 0; i < ctrl->num_engines; i++) {
		struct qs_dma_engine *engine = &ctrl->engines[i];

		spin_lock(&engine->queue_lock);
		list_for_each_entry_safe(req, tmp, &engine->pending_queue, node) {
			list_del(&req->node);
			kfree(req);
		}
		spin_unlock(&engine->queue_lock);
	}

	pr_info("qs_dma: controller cleaned up\n");
}

/* ============================================================================
 * 获取全局性能统计
 * ============================================================================ */
void qs_dma_get_stats(struct qs_dma_controller *ctrl,
                      struct qs_dma_perf_stats *stats)
{
	int i;
	struct qs_dma_engine *engine;

	if (!ctrl || !stats)
		return;

	memset(stats, 0, sizeof(*stats));

	for (i = 0; i < ctrl->num_engines; i++) {
		engine = &ctrl->engines[i];
		stats->total_bytes += engine->stats.total_bytes;
		stats->total_requests += engine->stats.total_requests;
		stats->total_errors += engine->stats.total_errors;
		stats->irq_count += engine->stats.irq_count;
	}

	stats->last_update_ns = ktime_get_ns();
}

/* ============================================================================
 * 访问控制检查
 *
 * 为什么需要这个？
 * - 防止Trusted Domain越界访问Normal Domain
 * - 防止Normal Domain访问Trusted Domain
 * - 记录所有跨域访问用于审计
 * ============================================================================ */
int qs_dma_check_access(struct qs_dma_controller *ctrl,
                        int src_domain, int dst_domain,
                        dma_addr_t addr, size_t len)
{
	struct qs_dma_access_control *ac;
	struct qs_dma_domain *dst_dom;
	int i, allowed = 0;
	unsigned long flags;

	if (!ctrl || src_domain < 0 || src_domain >= 2 || dst_domain < 0 || dst_domain >= 2)
		return -EINVAL;

	ac = &ctrl->access_ctrl;
	dst_dom = &ac->domains[dst_domain];

	/* 检查目标地址是否在允许范围内 */
	for (i = 0; i < dst_dom->num_regions; i++) {
		if (addr >= dst_dom->allowed_regions[i].start &&
		    addr + len <= dst_dom->allowed_regions[i].end) {
			allowed = 1;
			break;
		}
	}

	/* 记录审计日志 */
	spin_lock_irqsave(&ac->lock, flags);
	ac->audit_log[ac->audit_idx].timestamp_ns = ktime_get_ns();
	ac->audit_log[ac->audit_idx].src_domain = src_domain;
	ac->audit_log[ac->audit_idx].dst_domain = dst_domain;
	ac->audit_log[ac->audit_idx].addr = addr;
	ac->audit_log[ac->audit_idx].len = len;
	ac->audit_log[ac->audit_idx].result = allowed ? 0 : -1;

	ac->audit_idx = (ac->audit_idx + 1) % AUDIT_LOG_SIZE;

	if (!allowed)
		ac->total_violations++;

	spin_unlock_irqrestore(&ac->lock, flags);

	return allowed ? 0 : -EACCES;
}
