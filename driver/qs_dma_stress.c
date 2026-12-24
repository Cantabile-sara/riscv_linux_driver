#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <time.h>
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

static uint64_t now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000 + (uint64_t)(ts.tv_nsec / 1000000);
}

int main(int argc, char **argv)
{
    const char *devnode = "/dev/quard-star-dma";
    uint32_t len = 256;
    uint64_t duration_ms = 5000;
    uint64_t report_ms = 1000;

    if (argc >= 2) {
        len = (uint32_t)strtoul(argv[1], NULL, 0);
    }
    if (argc >= 3) {
        duration_ms = (uint64_t)strtoull(argv[2], NULL, 0);
    }
    if (argc >= 4) {
        report_ms = (uint64_t)strtoull(argv[3], NULL, 0);
    }

    int fd = open(devnode, O_RDWR);
    if (fd < 0) die("open /dev/quard-star-dma");

    uint64_t dma_addr;
    if (ioctl(fd, QS_DMA_IOCTL_GET_DMA, &dma_addr) < 0)
        die("ioctl GET_DMA");

    void *buf = mmap(NULL, len, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (buf == MAP_FAILED) die("mmap");

    struct qs_dma_req req = {
        .src = 0,
        .dst = dma_addr,
        .len = len,
        .flags = 0,
    };

    uint64_t start = now_ms();
    uint64_t last = start;
    uint64_t total = 0;
    uint64_t errors = 0;

    while (now_ms() - start < duration_ms) {
        int ret = ioctl(fd, QS_DMA_IOCTL_SUBMIT, &req);
        if (ret < 0) {
            errors++;
        } else {
            total++;
        }

        uint64_t t = now_ms();
        if (t - last >= report_ms) {
            printf("[DMA] total=%llu errors=%llu\n",
                   (unsigned long long)total,
                   (unsigned long long)errors);
            last = t;
        }
    }

    printf("[DMA] done. total=%llu errors=%llu\n",
           (unsigned long long)total,
           (unsigned long long)errors);

    munmap(buf, len);
    close(fd);
    return 0;
}
