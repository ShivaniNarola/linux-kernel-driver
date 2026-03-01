#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/gpio.h>
#include <linux/cdev.h>
#include <linux/device.h>

#define DEVICE_NAME "led_driver"
#define GPIO_LED    533

static dev_t dev_number;
static struct cdev led_cdev;
static struct class *led_class;

static int led_open(struct inode *inode, struct file *file)
{
    pr_info("led_driver: Device opened\n");
    return 0;
}

static int led_release(struct inode *inode, struct file *file)
{
    pr_info("led_driver: Device closed\n");
    return 0;
}

static ssize_t led_write(struct file *file, const char __user *buf,
                         size_t len, loff_t *offset)
{
    char value;

    if (copy_from_user(&value, buf, 1))
        return -EFAULT;

    if (value == '1') {
        gpio_set_value(GPIO_LED, 1);
        pr_info("led_driver: LED ON\n");
    } else if (value == '0') {
        gpio_set_value(GPIO_LED, 0);
        pr_info("led_driver: LED OFF\n");
    } else {
        pr_info("led_driver: Invalid input. Use 0 or 1.\n");
    }

    return len;
}

static struct file_operations fops = {
    .owner   = THIS_MODULE,
    .open    = led_open,
    .release = led_release,
    .write   = led_write,
};

static int __init led_init(void)
{
    int ret;

    // Allocate device number
    ret = alloc_chrdev_region(&dev_number, 0, 1, DEVICE_NAME);
    if (ret < 0) {
        pr_err("led_driver: Failed to allocate device number\n");
        return ret;
    }

    // Register char device
    cdev_init(&led_cdev, &fops);
    ret = cdev_add(&led_cdev, dev_number, 1);
    if (ret < 0) {
        unregister_chrdev_region(dev_number, 1);
        return ret;
    }

    // Create device class
    led_class = class_create(DEVICE_NAME);
    if (IS_ERR(led_class)) {
        cdev_del(&led_cdev);
        unregister_chrdev_region(dev_number, 1);
        return PTR_ERR(led_class);
    }

    // Create device node automatically in /dev
    device_create(led_class, NULL, dev_number, NULL, DEVICE_NAME);

    // Request GPIO
    ret = gpio_request(GPIO_LED, "led_gpio");
    if (ret) {
        device_destroy(led_class, dev_number);
        class_destroy(led_class);
        cdev_del(&led_cdev);
        unregister_chrdev_region(dev_number, 1);
        return ret;
    }

    gpio_direction_output(GPIO_LED, 0);

    pr_info("led_driver: Module loaded. Device: /dev/%s\n", DEVICE_NAME);
    return 0;
}

static void __exit led_exit(void)
{
    gpio_set_value(GPIO_LED, 0);
    gpio_free(GPIO_LED);
    device_destroy(led_class, dev_number);
    class_destroy(led_class);
    cdev_del(&led_cdev);
    unregister_chrdev_region(dev_number, 1);
    pr_info("led_driver: Module unloaded\n");
}

module_init(led_init);
module_exit(led_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Shivani");
MODULE_DESCRIPTION("LED driver for Raspberry Pi GPIO 21");
