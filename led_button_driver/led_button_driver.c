#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/gpio.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/interrupt.h>
#include <linux/irq.h>

#define DEVICE_NAME "led_button_driver"
#define GPIO_LED    533
#define GPIO_BUTTON 534

static dev_t dev_number;
static struct cdev led_cdev;
static struct class *led_class;

static int led_state = 0;
static int irq_number;

/* ---------- Button Interrupt Handler ---------- */
static irqreturn_t button_isr(int irq, void *data)
{
    led_state = !led_state;   // Toggle LED state
    gpio_set_value(GPIO_LED, led_state);

    pr_info("led_button_driver: Button pressed -> LED %s\n",
            led_state ? "ON" : "OFF");

    return IRQ_HANDLED;
}

/* ---------- File operations (optional user control) ---------- */
static int led_open(struct inode *inode, struct file *file)
{
    pr_info("led_button_driver: Device opened\n");
    return 0;
}

static int led_release(struct inode *inode, struct file *file)
{
    pr_info("led_button_driver: Device closed\n");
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
        led_state = 1;
        pr_info("led_button_driver: LED ON (via write)\n");
    } else if (value == '0') {
        gpio_set_value(GPIO_LED, 0);
        led_state = 0;
        pr_info("led_button_driver: LED OFF (via write)\n");
    }

    return len;
}

static struct file_operations fops = {
    .owner   = THIS_MODULE,
    .open    = led_open,
    .release = led_release,
    .write   = led_write,
};

/* ---------- Init Module ---------- */
static int __init led_button_init(void)
{
    int ret;

    // Allocate device number
    ret = alloc_chrdev_region(&dev_number, 0, 1, DEVICE_NAME);
    if (ret < 0)
        return ret;

    // Register char device
    cdev_init(&led_cdev, &fops);
    ret = cdev_add(&led_cdev, dev_number, 1);
    if (ret < 0)
        goto unregister_region;

    // Create device class
    led_class = class_create(DEVICE_NAME);   // kernel 6.12 signature
    if (IS_ERR(led_class)) {
        ret = PTR_ERR(led_class);
        goto del_cdev;
    }

    // Create device node
    device_create(led_class, NULL, dev_number, NULL, DEVICE_NAME);

    /* Request LED GPIO */
    ret = gpio_request(GPIO_LED, "led_gpio");
    if (ret)
        goto destroy_device;

    gpio_direction_output(GPIO_LED, 0);

    /* Request Button GPIO */
    ret = gpio_request(GPIO_BUTTON, "button_gpio");
    if (ret)
        goto free_led;

    gpio_direction_input(GPIO_BUTTON);

    /* Map GPIO to IRQ */
    irq_number = gpio_to_irq(GPIO_BUTTON);
    if (irq_number < 0) {
        ret = irq_number;
        goto free_button;
    }

    /* Request IRQ for button (falling edge) */
    ret = request_irq(irq_number, button_isr,
                      IRQF_TRIGGER_FALLING | IRQF_TRIGGER_RISING,
                      "button_irq", NULL);
    if (ret)
        goto free_button;

    pr_info("led_button_driver: Loaded. LED on GPIO%d, Button on GPIO%d\n",
            GPIO_LED, GPIO_BUTTON);
    return 0;

free_button:
    gpio_free(GPIO_BUTTON);
free_led:
    gpio_free(GPIO_LED);
destroy_device:
    device_destroy(led_class, dev_number);
    class_destroy(led_class);
del_cdev:
    cdev_del(&led_cdev);
unregister_region:
    unregister_chrdev_region(dev_number, 1);
    return ret;
}

/* ---------- Exit Module ---------- */
static void __exit led_button_exit(void)
{
    free_irq(irq_number, NULL);
    gpio_free(GPIO_BUTTON);
    gpio_set_value(GPIO_LED, 0);
    gpio_free(GPIO_LED);
    device_destroy(led_class, dev_number);
    class_destroy(led_class);
    cdev_del(&led_cdev);
    unregister_chrdev_region(dev_number, 1);

    pr_info("led_button_driver: Unloaded\n");
}

module_init(led_button_init);
module_exit(led_button_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Shivani");
MODULE_DESCRIPTION("LED + Button Interrupt Driver for Raspberry Pi GPIO 21/22");
