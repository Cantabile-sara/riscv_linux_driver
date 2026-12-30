#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/device.h>
#include <linux/cdev.h>

#define DEVICE_NAME "my_test_dev"
#define CLASS_NAME  "my_test_class"

static dev_t dev_num;           // 设备号（包含主、次设备号）
static struct cdev my_cdev;     // 字符设备结构体
static struct class *my_class;  // 设备类
static struct device *my_device;// 设备节点

static int my_open(struct inode *inode, struct file *file) {
    pr_info("MyDriver: Device opened\n");
    return 0;
}

static int my_release(struct inode *inode, struct file *file) {
    pr_info("MyDriver: Device closed\n");
    return 0;
}

static ssize_t my_read(struct file *file, char __user *buf, size_t len, loff_t *offset) {
    char data[] = "Hello from modern kernel\n";
    size_t datalen = sizeof(data);

    if (*offset >= datalen) return 0;
    if (copy_to_user(buf, data, datalen)) return -EFAULT;

    *offset += datalen;
    return datalen;
}

static struct file_operations fops = {
    .owner = THIS_MODULE,
    .open = my_open,
    .release = my_release,
    .read = my_read,
};

static int __init my_driver_init(void) {
    // 1. 动态申请设备号 (Modern way)
    if (alloc_chrdev_region(&dev_num, 0, 1, DEVICE_NAME) < 0) {
        pr_err("Failed to allocate char dev region\n");
        return -1;
    }

    // 2. 初始化 cdev 并绑定 fops
    cdev_init(&my_cdev, &fops);
    my_cdev.owner = THIS_MODULE;

    // 3. 将 cdev 注册到内核
    if (cdev_add(&my_cdev, dev_num, 1) < 0) {
        unregister_chrdev_region(dev_num, 1);
        return -1;
    }

    // 4. 创建类 (自动生成 /sys/class/...)
    my_class = class_create(CLASS_NAME);
    if (IS_ERR(my_class)) {
        /*释放资源*/
        cdev_del(&my_cdev);
        unregister_chrdev_region(dev_num, 1);
        return PTR_ERR(my_class);
    }

    // 5. 创建设备 (自动生成 /dev/my_test_dev)
    my_device = device_create(my_class, NULL, dev_num, NULL, DEVICE_NAME);
    if (IS_ERR(my_device)) {
        class_destroy(my_class);
        cdev_del(&my_cdev);
        unregister_chrdev_region(dev_num, 1);
        return PTR_ERR(my_device);
    }

    pr_info("MyDriver: Modern driver loaded (Major: %d)\n", MAJOR(dev_num));
    return 0;
}

static void __exit my_driver_exit(void) {
    device_destroy(my_class, dev_num);      // 销毁设备
    class_destroy(my_class);               // 销毁类
    cdev_del(&my_cdev);                    // 注销 cdev
    unregister_chrdev_region(dev_num, 1);  // 释放设备号
    pr_info("MyDriver: Unloaded\n");
}

module_init(my_driver_init);
module_exit(my_driver_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("CHJ");