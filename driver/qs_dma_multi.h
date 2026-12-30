#ifndef QS_DMA_MULTI_H
#define QS_DMA_MULTI_H

#include <linux/types.h>
#include <linux/spinlock.h>
#include <linux/completion.h>
#include <linux/list.h>
#include <linux/ktime.h>

/* ============================================================================
 * 多DMA引擎架构的核心数据结构
 *
 * 设计思路：
 * 1. 将单个DMA引擎的状态独立出来（struct qs_dma_engine）
 * 2. 每个引擎有自己的队列、中断、完成机制
 * 3. 全局控制器（struct qs_dma_controller）管理所有引擎和请求分配
 * 4. 使用 spinlock 保护共享数据，避免死锁
 * ============================================================================ */

#define MAX_DMA_ENGINES 4
#define MAX_PENDING_REQUESTS 256
#define AUDIT_LOG_SIZE 1024

/* ============================================================================
 * 性能统计结构
 *
 * 为什么需要这个？
 * - 采集每个引擎的吞吐量、延迟、错误率
 * - 用于负载均衡决策
 * - 用于性能分析和瓶颈识别
 * ============================================================================ */
struct qs_dma_perf_stats {
	u64 total_bytes;           /* 总传输字节数 */
	u64 total_requests;        /* 总请求数 */
	u64 total_errors;          /* 总错误数 */
	u64 total_timeouts;        /* 超时次数 */

	/* 延迟统计（微秒） */
	u64 min_latency_us;
	u64 max_latency_us;
	u64 sum_latency_us;        /* 用于计算平均值 */

	/* 中断统计 */
	u64 irq_count;
	u64 irq_latency_sum_us;    /* 中断响应时间累计 */

	/* 时间戳 */
	u64 last_update_ns;
};

/* ============================================================================
 * 单个DMA引擎的状态结构
 *
 * 为什么要独立出来？
 * - 每个硬件DMA引擎是独立的，有自己的寄存器、中断、状态
 * - 这样设计便于扩展到任意数量的引擎
 * - 便于并行处理多个请求
 * ============================================================================ */
struct qs_dma_engine {
	int id;                    /* 引擎ID (0, 1, 2, ...) */
	void __iomem *bar;         /* 该引擎的BAR0虚拟地址 */
	int irq;                   /* 该引擎的中断号 */

	/* 请求队列 */
	struct list_head pending_queue;  /* 待处理请求队列 */
	spinlock_t queue_lock;           /* 保护队列的自旋锁 */

	/* 当前正在处理的请求 */
	struct qs_dma_request *current_req;
	struct completion done;    /* 请求完成信号 */

	/* 引擎状态 */
	bool in_flight;            /* 是否有请求在处理中 */
	u32 last_status;           /* 最后一次的硬件状态 */

	/* 性能统计 */
	struct qs_dma_perf_stats stats;

	/* 调试信息 */
	u64 last_activity_ns;      /* 最后一次活动的时间戳 */
};

/* ============================================================================
 * DMA请求结构（扩展版本）
 *
 * 为什么要扩展？
 * - 原来的 qs_dma_req 只有用户请求的参数
 * - 现在需要跟踪请求的生命周期：提交时间、完成时间、分配的引擎等
 * - 这些信息用于性能分析和故障排查
 * ============================================================================ */
struct qs_dma_request {
	struct qs_dma_req user_req;    /* 用户请求的参数 */
	struct list_head node;         /* 链表节点，用于队列 */

	int engine_id;                 /* 分配给哪个引擎 */
	int status;                    /* 请求状态 */

	/* 时间戳（纳秒） */
	u64 submit_time_ns;            /* 提交时间 */
	u64 start_time_ns;             /* 开始执行时间 */
	u64 complete_time_ns;          /* 完成时间 */

	/* 结果 */
	int result;                    /* 执行结果 (0=成功, <0=错误) */
	u32 hw_status;                 /* 硬件返回的状态 */
};

/* 请求状态定义 */
#define QS_DMA_REQ_PENDING    0    /* 等待中 */
#define QS_DMA_REQ_RUNNING    1    /* 执行中 */
#define QS_DMA_REQ_COMPLETED  2    /* 已完成 */
#define QS_DMA_REQ_FAILED     3    /* 失败 */

/* ============================================================================
 * 访问控制结构（用于跨域隔离）
 *
 * 为什么需要这个？
 * - Trusted Domain 和 Normal Domain 需要隔离
 * - DMA访问需要检查权限，防止越界
 * - 需要审计日志记录所有跨域访问
 * ============================================================================ */
struct qs_dma_domain {
	int domain_id;
	char name[32];

	/* 允许访问的内存范围 */
	struct {
		dma_addr_t start;
		dma_addr_t end;
	} allowed_regions[8];
	int num_regions;

	/* 访问权限 */
	u32 permissions;  /* READ=1, WRITE=2, EXECUTE=4 */
};

struct qs_dma_access_control {
	struct qs_dma_domain domains[2];  /* trusted + normal */
	spinlock_t lock;

	/* 审计日志 */
	struct {
		u64 timestamp_ns;
		int src_domain;
		int dst_domain;
		dma_addr_t addr;
		size_t len;
		int result;  /* 0=ALLOW, -1=DENY */
	} audit_log[AUDIT_LOG_SIZE];
	int audit_idx;
	u64 total_violations;
};

/* ============================================================================
 * 全局DMA控制器结构
 *
 * 为什么需要这个？
 * - 管理所有DMA引擎
 * - 实现请求队列、负载均衡、死锁检测
 * - 提供统一的接口给用户态
 * ============================================================================ */
struct qs_dma_controller {
	/* 引擎数组 */
	struct qs_dma_engine engines[MAX_DMA_ENGINES];
	int num_engines;

	/* 全局请求队列（用户提交的请求先进这里） */
	struct list_head global_queue;
	spinlock_t global_queue_lock;

	/* 并发控制 */
	struct mutex global_lock;
	atomic_t active_requests;

	/* 负载均衡 */
	int next_engine_idx;  /* round-robin 的下一个引擎索引 */

	/* 死锁检测 */
	struct timer_list deadlock_timer;
	u64 last_progress_bytes;
	int deadlock_check_interval_ms;

	/* 访问控制 */
	struct qs_dma_access_control access_ctrl;

	/* 全局统计 */
	struct {
		u64 total_requests_submitted;
		u64 total_requests_completed;
		u64 total_bytes_transferred;
		u64 total_errors;
	} global_stats;
};

/* ============================================================================
 * 负载均衡策略枚举
 * ============================================================================ */
enum qs_dma_lb_strategy {
	QS_DMA_LB_ROUND_ROBIN = 0,    /* 轮流分配 */
	QS_DMA_LB_QUEUE_DEPTH = 1,    /* 选择队列最短的引擎 */
	QS_DMA_LB_THROUGHPUT = 2,     /* 选择吞吐量最高的引擎 */
};

/* ============================================================================
 * 公共接口函数声明
 * ============================================================================ */

/* 初始化和清理 */
int qs_dma_controller_init(struct qs_dma_controller *ctrl, int num_engines);
void qs_dma_controller_cleanup(struct qs_dma_controller *ctrl);

/* 请求提交 */
int qs_dma_submit_request(struct qs_dma_controller *ctrl,
                          struct qs_dma_request *req);

/* 负载均衡 */
int qs_dma_select_engine(struct qs_dma_controller *ctrl,
                         enum qs_dma_lb_strategy strategy);

/* 性能统计 */
void qs_dma_get_stats(struct qs_dma_controller *ctrl,
                      struct qs_dma_perf_stats *stats);

/* 访问控制 */
int qs_dma_check_access(struct qs_dma_controller *ctrl,
                        int src_domain, int dst_domain,
                        dma_addr_t addr, size_t len);

#endif /* QS_DMA_MULTI_H */
