#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

#define QS_DMA_IOC_MAGIC 'q'
struct qs_dma_req {
    uint64_t src;
    uint64_t dst;
    uint32_t len;
    uint32_t flags;
};
#define QS_DMA_IOCTL_SUBMIT   _IOW(QS_DMA_IOC_MAGIC, 1, struct qs_dma_req)
#define QS_DMA_IOCTL_GET_DMA  _IOR(QS_DMA_IOC_MAGIC, 2, uint64_t)

static void die(const char *msg)
{
    perror(msg);
    exit(1);
}

int main(int argc, char **argv)
{
    //打开设备
    const char *devnode = "/dev/quard-star-dma";
    int fd = open(devnode, O_RDWR);
    if (fd < 0) die("open /dev/quard-star-dma");

    //获取DMA地址
    uint64_t dma_addr;
    if (ioctl(fd, QS_DMA_IOCTL_GET_DMA, &dma_addr) < 0)
        die("ioctl GET_DMA");

    size_t len = 256;
    void *buf = mmap(NULL, len, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (buf == MAP_FAILED) die("mmap");

    /* 设备产生数据 → DMA 写入我们的 buffer；src 忽略 */
    struct qs_dma_req req = {
        .src = 0,               /* 设备为源，忽略 */
        .dst = dma_addr,        /* 目标 = 我们的 buffer */
        .len = (uint32_t)len,
        .flags = 0,
    };

    int ret = ioctl(fd, QS_DMA_IOCTL_SUBMIT, &req);
    if (ret < 0) {
        fprintf(stderr, "ioctl SUBMIT failed: %s\n", strerror(errno));
        munmap(buf, len);
        close(fd);
        return 2;
    }

    /* 用 poll 等待 DMA 完成后再读 buffer */
    struct pollfd pfd = {
        .fd = fd,
        .events = POLLIN,
    };
    ret = poll(&pfd, 1, 5000);

    //poll失败，返回错误码
    if (ret < 0) {
        perror("poll");
        //这里需要进行内存释放
        munmap(buf, len);
        close(fd);
        return 3;
    }
    //poll超时，返回错误码
    if (ret == 0) {
        fprintf(stderr, "poll timeout: DMA did not complete in 5s\n");
        //这里需要进行内存释放
        munmap(buf, len);
        close(fd);
        return 4;
    }
    //poll返回的事件不是POLLIN，返回错误码
    if (!(pfd.revents & POLLIN)) {
        fprintf(stderr, "poll returned unexpected events: 0x%x\n", pfd.revents);
        munmap(buf, len);
        close(fd);
        return 5;
    }

    /* DMA 已完成，可安全读取 buffer */
    ((char *)buf)[len - 1] = '\0';
    printf("DMA OK. Device wrote: %s\n", (char *)buf);

    munmap(buf, len);
    close(fd);
    return 0;
}

