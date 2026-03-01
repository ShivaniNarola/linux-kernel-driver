#include <linux/module.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/gpio.h>
#include <linux/interrupt.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/jiffies.h>

#define DRIVER_NAME "led_button_driver"
#define CLASS_NAME  "led_button_class"

#define GPIO_LED    533
#define GPIO_BTN    534
#define DEBOUNCE_TIME_MS 20  // 20ms debounce

static dev_t dev;
static struct cdev cdev;
static struct class *cls;

static unsigned int irqNumber;
static bool led_state = 0;
static unsigned long last_jiffies = 0;

// IRQ handler with software debounce
static irqreturn_t btn_irq_handler(int irq, void *dev_id)
{
    unsigned long diff = jiffies - last_jiffies;

    if (diff < msecs_to_jiffies(DEBOUNCE_TIME_MS))
        return IRQ_HANDLED;

    last_jiffies = jiffies;

    led_state = !led_state;               // toggle LED state
    gpio_set_value(GPIO_LED, led_state);  // set GPIO
    pr_info("Button pressed! LED state: %d\n", led_state);

    return IRQ_HANDLED;
}

// File operations (optional, can read/write LED state)
static ssize_t led_read(struct file *filp, char __user *buf, size_t len, loff_t *off)
{
    char state = led_state + '0';
    if (copy_to_user(buf, &state, 1))
        return -EFAULT;
    return 1;
}

static ssize_t led_write(struct file *filp, const char __user *buf, size_t len, loff_t *off)
{
    char val;
    if (copy_from_user(&val, buf, 1))
        return -EFAULT;

    if (val == '1')
        led_state = true;
    else if (val == '0')
        led_state = false;
    gpio_set_value(GPIO_LED, led_state);
    return len;
}

static int led_open(struct inode *inode, struct file *file) { return 0; }
static int led_release(struct inode *inode, struct file *file) { return 0; }

static struct file_operations fops = {
    .owner   = THIS_MODULE,
    .read    = led_read,
    .write   = led_write,
    .open    = led_open,
    .release = led_release,
};

// Module init
static int __init led_button_init(void)
{
    int ret;

    // Allocate device number
    if (alloc_chrdev_region(&dev, 0, 1, DRIVER_NAME) < 0) {
        pr_err("Failed to allocate char device\n");
        return -1;
    }

    cdev_init(&cdev, &fops);
    cdev_add(&cdev, dev, 1);

    cls = class_create(CLASS_NAME);
    device_create(cls, NULL, dev, NULL, DRIVER_NAME);

    // Setup LED GPIO
    if (!gpio_is_valid(GPIO_LED) || gpio_request(GPIO_LED, "LED") < 0) {
        pr_err("Failed to request LED GPIO\n");
        goto fail;
    }
    gpio_direction_output(GPIO_LED, led_state);

    // Setup Button GPIO
    if (!gpio_is_valid(GPIO_BTN) || gpio_request(GPIO_BTN, "BUTTON") < 0) {
        pr_err("Failed to request Button GPIO\n");
        goto free_led;
    }
    gpio_direction_input(GPIO_BTN);
   // gpio_set_debounce(GPIO_BTN, 0); // optional, 0 because we use software debounce

    // Map GPIO to IRQ
    irqNumber = gpio_to_irq(GPIO_BTN);
    ret = request_irq(irqNumber, btn_irq_handler, IRQF_TRIGGER_RISING | IRQF_TRIGGER_FALLING, "btn_irq", NULL);
    if (ret) {
        pr_err("Failed to request IRQ\n");
        goto free_btn;
    }

    pr_info("LED Button Driver loaded\n");
    return 0;

free_btn:
    gpio_free(GPIO_BTN);
free_led:
    gpio_free(GPIO_LED);
fail:
    cdev_del(&cdev);
    device_destroy(cls, dev);
    class_destroy(cls);
    unregister_chrdev_region(dev, 1);
    return -1;
}

// Module exit
static void __exit led_button_exit(void)
{
    free_irq(irqNumber, NULL);
    gpio_set_value(GPIO_LED, 0);
    gpio_free(GPIO_BTN);
    gpio_free(GPIO_LED);

    device_destroy(cls, dev);
    class_destroy(cls);
    cdev_del(&cdev);
    unregister_chrdev_region(dev, 1);

    pr_info("LED Button Driver removed\n");
}

module_init(led_button_init);
module_exit(led_button_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Shivani Narola");
MODULE_DESCRIPTION("Raspberry Pi LED toggle with button and debounce");
