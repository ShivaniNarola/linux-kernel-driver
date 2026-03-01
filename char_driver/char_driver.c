#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/module.h>
#include <linux/kdev_t.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/slab.h>                 // kmalloc()
#include <linux/uaccess.h>              // copy_to/from_user()
#include <linux/err.h>

#define mem_size 1024                   // Memory Size

dev_t dev = 0;
static struct class *dev_class;
static struct cdev etx_cdev;
uint8_t *kernel_buffer;

/* Function Prototypes */
static int __init etx_driver_init(void);
static void __exit etx_driver_exit(void);
static int etx_open(struct inode *inode, struct file *file);
static int etx_release(struct inode *inode, struct file *file);
static ssize_t etx_read(struct file *filp, char __user *buf, size_t len, loff_t *off);
static ssize_t etx_write(struct file *filp, const char *buf, size_t len, loff_t *off);

/* Devnode function to set permissions to 666 */
static char *etx_devnode(const struct device *dev, umode_t *mode)
{
    if (mode)
        *mode = 0666;  // read/write for all users
    return NULL;
}

/* File Operations structure */
static struct file_operations fops = {
    .owner   = THIS_MODULE,
    .read    = etx_read,
    .write   = etx_write,
    .open    = etx_open,
    .release = etx_release,
};

/* Open device */
static int etx_open(struct inode *inode, struct file *file)
{
    pr_info("Device File Opened...!!!\n");
    return 0;
}

/* Close device */
static int etx_release(struct inode *inode, struct file *file)
{
    pr_info("Device File Closed...!!!\n");
    return 0;
}

/* Read from device */
static ssize_t etx_read(struct file *filp, char __user *buf, size_t len, loff_t *off)
{
    if (copy_to_user(buf, kernel_buffer, mem_size)) {
        pr_err("Data Read : Err!\n");
    }
    pr_info("Data Read : Done!\n");
    return mem_size;
}

/* Write to device */
static ssize_t etx_write(struct file *filp, const char __user *buf, size_t len, loff_t *off)
{
    if (copy_from_user(kernel_buffer, buf, len)) {
        pr_err("Data Write : Err!\n");
    }
    pr_info("Data Write : Done!\n");
    return len;
}

/* Module Init */
static int __init etx_driver_init(void)
{
    /* Allocate Major number */
    if ((alloc_chrdev_region(&dev, 0, 1, "etx_Dev")) < 0) {
        pr_err("Cannot allocate major number\n");
        return -1;
    }
    pr_info("Major = %d Minor = %d \n", MAJOR(dev), MINOR(dev));

    /* Create cdev structure */
    cdev_init(&etx_cdev, &fops);

    /* Add character device to the system */
    if ((cdev_add(&etx_cdev, dev, 1)) < 0) {
        pr_err("Cannot add the device to the system\n");
        goto r_class;
    }

    /* Create struct class */
    if (IS_ERR(dev_class = class_create("etx_class"))) {
        pr_err("Cannot create the struct class\n");
        goto r_class;
    }

    /* Assign devnode function for 666 permissions */
    dev_class->devnode = etx_devnode;

    /* Create device */
    if (IS_ERR(device_create(dev_class, NULL, dev, NULL, "etx_device"))) {
        pr_err("Cannot create the device\n");
        goto r_device;
    }

    /* Allocate kernel memory */
    if (!(kernel_buffer = kmalloc(mem_size, GFP_KERNEL))) {
        pr_err("Cannot allocate memory in kernel\n");
        goto r_device;
    }

    strcpy(kernel_buffer, "Hello_World");
    pr_info("Device Driver Insert...Done!!!\n");
    return 0;

r_device:
    class_destroy(dev_class);
r_class:
    unregister_chrdev_region(dev, 1);
    return -1;
}

/* Module Exit */
static void __exit etx_driver_exit(void)
{
    kfree(kernel_buffer);
    device_destroy(dev_class, dev);
    class_destroy(dev_class);
    cdev_del(&etx_cdev);
    unregister_chrdev_region(dev, 1);
    pr_info("Device Driver Remove...Done!!!\n");
}

module_init(etx_driver_init);
module_exit(etx_driver_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Shivani Narola");
MODULE_DESCRIPTION("Simple character driver");
