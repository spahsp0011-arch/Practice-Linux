#include <linux/init.h>
#include <linux/module.h>
#include <linux/types.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/errno.h>
#include <linux/uaccess.h>
#include <linux/delay.h>
#include <linux/ioport.h>
#include <asm/io.h>
#include <linux/interrupt.h>
#include <linux/gpio.h>
#include <linux/timer.h>
#include <asm/delay.h>

#include "my_ioctl.h"

#define MAX_BUF 26

static unsigned int device_major = 120;
static unsigned int device_minor_start = 4;
static unsigned int device_minor_count = 1;
static dev_t devt;
static struct cdev *my_cdev;

#define RP1_PERI_BASE		0x1f00000000UL
#define TRIG_GPIO		27
#define LED_R_GPIO		17
#define LED_G_GPIO		22
#define GPIO_KEY 16

/* IO_BANK0 */
#define IO_PHY_BASE		(RP1_PERI_BASE + 0xd0000)
#define IO_PHY_SIZE		0x100
#define IO_GPIOn_CTRL(n)	(0x004 + (n) * 8)

/* SYS_RIO0 */
#define RIO_PHY_BASE		(RP1_PERI_BASE + 0xe0000)
#define RIO_PHY_SIZE		0x4000
#define RIO_SET_OUT		0x2000
#define RIO_SET_OE		0x2004
#define RIO_CLR_OUT		0x3000
#define RIO_CLR_OE		0x3004

/* PADS_BANK0 */
#define PADS_PHY_BASE		(RP1_PERI_BASE + 0xf0000)
#define PADS_PHY_SIZE		0x100
#define PADS_GPIOn(n)		(0x04 + (n) * 4)

#define CONF_REQUEST_MEM_REGION_EN 0

static volatile unsigned long io_base;
static volatile unsigned long rio_base;
static volatile unsigned long pads_base;
#if CONF_REQUEST_MEM_REGION_EN
static struct resource *io_mem;
static struct resource *rio_mem;
static struct resource *pads_mem;
#endif

#define GPIO_BASE 569
#define GPIO_ECHO 20 
int irq_key;
static int irq_enabled = 0;

#include <linux/platform_device.h>
#define DEVICE_NAME "my_hcsr04"

#include <linux/version.h>
#include <linux/mod_devicetable.h>
#include <linux/property.h>

static resource_size_t io_phy_base;
static resource_size_t io_phy_size;
static resource_size_t rio_phy_base;
static resource_size_t rio_phy_size;
static resource_size_t pads_phy_base;
static resource_size_t pads_phy_size;
static int irq;

#include <linux/sched.h>
#include <linux/wait.h>
static DECLARE_WAIT_QUEUE_HEAD(my_waitqueue);
static int my_flag;
static int isr_count;
static int isr_key_count;
static int dist_us;
static struct timer_list timer;
static int key_2sec_check;

#include <linux/version.h>
#include <linux/mod_devicetable.h>
#include <linux/property.h>

static struct pwm_device *buzzer_pwm;


static void key_interrupt_init(void)
{
	iowrite32((ioread32((void *)(pads_base + PADS_GPIOn(GPIO_KEY))) & ~(0x3 << 2)) | (0x1 << 6), (void *)(pads_base + PADS_GPIOn(GPIO_KEY)));
}

static void led_init(void)
{
	/* Implement code */
	iowrite32((0x1 << LED_R_GPIO), (void *)(rio_base + RIO_CLR_OUT));
	iowrite32((0x1 << LED_R_GPIO), (void *)(rio_base + RIO_SET_OE));
	iowrite32((ioread32((void *)(io_base + IO_GPIOn_CTRL(LED_R_GPIO))) & ~((0xf << 12) | (0x1f << 0))) | (0x5 << 0), (void *)(io_base + IO_GPIOn_CTRL(LED_R_GPIO)));
	iowrite32((ioread32((void *)(pads_base + PADS_GPIOn(LED_R_GPIO))) & ~(0x1 << 7)) | (0x1 << 6), (void *)(pads_base + PADS_GPIOn(LED_R_GPIO)));

	iowrite32((0x1 << LED_G_GPIO), (void *)(rio_base + RIO_CLR_OUT));
	iowrite32((0x1 << LED_G_GPIO), (void *)(rio_base + RIO_SET_OE));
	iowrite32((ioread32((void *)(io_base + IO_GPIOn_CTRL(LED_G_GPIO))) & ~((0xf << 12) | (0x1f << 0))) | (0x5 << 0), (void *)(io_base + IO_GPIOn_CTRL(LED_G_GPIO)));
	iowrite32((ioread32((void *)(pads_base + PADS_GPIOn(LED_G_GPIO))) & ~(0x1 << 7)) | (0x1 << 6), (void *)(pads_base + PADS_GPIOn(LED_G_GPIO)));
}

static void led_on(int LED)
{
	iowrite32((0x1 << LED), (void *)(rio_base + RIO_SET_OUT));
}

static void led_off(int LED)
{
	iowrite32((0x1 << LED), (void *)(rio_base + RIO_CLR_OUT));
}

static void hcsr04_init(void)
{
	iowrite32((0x1 << TRIG_GPIO), (void *)(rio_base + RIO_CLR_OUT));
	iowrite32((0x1 << TRIG_GPIO), (void *)(rio_base + RIO_SET_OE));
	iowrite32((ioread32((void *)(io_base + IO_GPIOn_CTRL(TRIG_GPIO))) & ~((0xf << 12) | (0x1f << 0))) | (0x5 << 0), (void *)(io_base + IO_GPIOn_CTRL(TRIG_GPIO)));
	iowrite32((ioread32((void *)(pads_base + PADS_GPIOn(TRIG_GPIO))) & ~(0x1 << 7)) | (0x1 << 6), (void *)(pads_base + PADS_GPIOn(TRIG_GPIO)));
}

static void hcsr04_trig_high(void)
{
	iowrite32((0x1 << TRIG_GPIO), (void *)(rio_base + RIO_SET_OUT));
}

static void hcsr04_trig_low(void)
{
	iowrite32((0x1 << TRIG_GPIO), (void *)(rio_base + RIO_CLR_OUT));
}

static void hcsr04_interrupt_init(void)
{
	iowrite32((ioread32((void *)(pads_base + PADS_GPIOn(GPIO_ECHO))) & ~(0x3 << 2)) | (0x1 << 6), (void *)(pads_base + PADS_GPIOn(GPIO_ECHO)));
}

static int buzzer_on(int freq)
{
	struct pwm_state state;

	if(freq <= 0) {
		return -EINVAL;
	}

	pwm_init_state(buzzer_pwm, &state);
	state.period = NSEC_PER_SEC / freq;
	state.duty_cycle = state.period / 2;
	state.enabled = true;

	return pwm_apply_might_sleep(buzzer_pwm, &state);
}

static void buzzer_off(void)
{
	struct pwm_state state;

	pwm_init_state(buzzer_pwm, &state);
	state.duty_cycle = 0;
	state.enabled = false;
	pwm_apply_might_sleep(buzzer_pwm, &state);
}


static long device_ioctl(struct file *filp, unsigned int cmd, unsigned long arg)
{
	int ret = 0, data;

	printk("devtest: device_ioctl (minor = %d)\n", iminor(filp->f_path.dentry->d_inode));
	switch(cmd) {
		case MY_IOCTL_CMD_GET_DIST:
			printk("devtest: MY_IOCTL_CMD_GET_DIST\n");

			isr_count = 0;
			my_flag = 0;
			hcsr04_trig_high();
			usleep_range(10,20);
			hcsr04_trig_low();
			printk("devtest: waiting hcsr04 event\n");

			if(wait_event_interruptible(my_waitqueue, my_flag != 0)){
				printk("devtest: interrupted\n");
				return -ERESTARTSYS;
			}

			if(copy_to_user((int *)arg, &dist_us, sizeof(int))) {
				return -EFAULT;
			}
		break;

		case MY_IOCTL_CMD_LED_ON_R:

			led_on(LED_R_GPIO);
		break;

		case MY_IOCTL_CMD_LED_OFF_R:

			led_off(LED_R_GPIO);
			break;

		case MY_IOCTL_CMD_LED_ON_G:

			led_on(LED_G_GPIO);
		break;

		case MY_IOCTL_CMD_LED_OFF_G:

			led_off(LED_G_GPIO);
		break;
		case MY_IOCTL_CMD_BUZZER_ON:
			if(copy_from_user(&data, (int *)arg, sizeof(int))) {
				return -EFAULT;
			}
			printk("devtest: MY_IOCTL_CMD_BUZZER_ON(%d Hz)\n", data);
			ret = buzzer_on(data);
			break;
		case MY_IOCTL_CMD_BUZZER_OFF:
			printk("devtest: MY_IOCTL_CMD_BUZZER_OFF\n");
			buzzer_off();
			break;	
		case MY_IOCTL_CMD_TWO:
			data = key_2sec_check;
			if(copy_to_user((int *)arg, &data, sizeof(int))){
	
				return -EFAULT;
			}
		break;
		case MY_IOCTL_LOCK_ENTER_PASSWORD:
			if(copy_from_user(&data, (int *)arg, sizeof(int))) {
				return -EFAULT;
			}		
			if(data == 1);
		break;
		default:
			printk("devtest: unknown command\n");
			ret = -EINVAL;
		break;
	}

	return ret;
}

static ssize_t device_read(struct file *filp, char __user *buf, size_t count, loff_t *f_pos)
{
	printk("devtest: device_read (minor = %d)\n", iminor(filp->f_path.dentry->d_inode));
	return 0;
}

static ssize_t device_write(struct file *filp, const char __user *buf, size_t count, loff_t *f_pos)
{
	printk("devtest: device_write (minor = %d)\n", iminor(filp->f_path.dentry->d_inode));
	return 0;
}

static int device_open(struct inode *inode, struct file *filp)
{
	printk("devtest: device_open (minor = %d)\n", iminor(inode));
	return 0;
}

static int device_release(struct inode *inode, struct file *filp)
{
	printk("devtest: device_release\n");
	return 0;
}


static const struct file_operations my_fops = {
	.owner = THIS_MODULE,
	.open = device_open,
	.release = device_release,
	.read = device_read,
	.write = device_write,
	.unlocked_ioctl = device_ioctl,
};


irqreturn_t key_isr(int irq, void *dev_id)
{
	// 타이머 인터럽트 발생 flag
	isr_key_count++;

	return IRQ_HANDLED;
}

irqreturn_t key_handler(int irq, void *dev_id)
{
	int ret;

	if(isr_key_count % 2 == 1) {
		add_timer(&timer);
	}
	else {
		del_timer(&timer);
	}

	return IRQ_WAKE_THREAD;
}

static void timer_handler(struct timer_list *timer)
{
	key_2sec_check = 1;

	mod_timer(timer, jiffies + (2 * HZ));
}

irqreturn_t hcsr04_isr(int irq, void *dev_id)
{

	static ktime_t rising_time, falling_time;
	isr_count++;
	printk("devtest: hcsr04_isr(): isr_count = %d\n",isr_count);

	if(isr_count == 1){
		rising_time = ktime_get();
	}
	else if(isr_count == 2){
		falling_time = ktime_get();
		dist_us = ktime_us_delta(falling_time, rising_time);
		printk("devtest: distance = %d us\n", dist_us);
		my_flag = 1;
		wake_up_interruptible(&my_waitqueue);
	}

	return IRQ_HANDLED;
}

static const struct of_device_id my_hcsr04_of_match[] = {
	{ .compatible = "my-hcsr04", },
	{ },
};
MODULE_DEVICE_TABLE(of, my_hcsr04_of_match);

static int driver_probe(struct platform_device *pdev)
{
	int ret;
	struct resource *res;

	printk("devtest: device_init\n");

	devt = MKDEV(device_major, device_minor_start);
	ret = register_chrdev_region(devt, device_minor_count, "my_device");
	if(ret < 0) {
		printk("devtest: can't get major %d\n", device_major);
		goto err0;
	}

	my_cdev = cdev_alloc();
	my_cdev->ops = &my_fops;
	my_cdev->owner = THIS_MODULE;
	ret = cdev_add(my_cdev, devt, device_minor_count);
	if(ret) {
		printk("devtest: can't add device %d\n", devt);
		goto err1;
	}

	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	if (!res) {
		printk("devtest: can't allocate resource\n");
		ret = -ENODEV;
		goto err9;
	}
	io_phy_base = res->start;
	io_phy_size = res->end - res->start;

	res = platform_get_resource(pdev, IORESOURCE_MEM, 1);
	if (!res) {
		printk("devtest: can't allocate resource\n");
		ret = -ENODEV;
		goto err9;
	}
	rio_phy_base = res->start;
	rio_phy_size = res->end - res->start;

	res = platform_get_resource(pdev, IORESOURCE_MEM, 2);
	if (!res) {
		printk("devtest: can't allocate resource\n");
		ret = -ENODEV;
		goto err9;
	}
	pads_phy_base = res->start;
	pads_phy_size = res->end - res->start;

	irq = platform_get_irq(pdev, 0);
	if (irq <= 0) {
		printk("devtest: can't find IRQ\n");
		ret = -ENODEV;
		goto err9;
	}

	io_base = (unsigned long)ioremap(io_phy_base, io_phy_size);
	if (io_base == 0) {
		printk("devtest: ioremap error\n");
		ret = -EIO;
		goto err5;
	}

	rio_base = (unsigned long)ioremap(rio_phy_base, rio_phy_size);
	if (rio_base == 0) {
		printk("devtest: ioremap error\n");
		ret = -EIO;
		goto err6;
	}

	pads_base = (unsigned long)ioremap(pads_phy_base, pads_phy_size);
	if (pads_base == 0) {
		printk("devtest: ioremap error\n");
		ret = -EIO;
		goto err7;
	}

	led_init();
	hcsr04_init();
	hcsr04_interrupt_init();
	key_interrupt_init
	timer_setup(&timer, timer_handler, 0);
	timer.expires = jiffies + (2 * HZ);
	add_timer(&timer);

	irq_key = irq;
	if(request_irq(irq_key, hcsr04_isr, 0, "hcsr04_int", NULL)) {
		printk("devtest: IRQ %d is not free\n", irq_key);
		ret = -EIO;
		goto err8;
	}
	printk("devtest: IRQ %d is enabled\n", irq_key);
	irq_enabled = 1;

	return 0;
err8:
	iounmap((void *)pads_base);
err7:
	iounmap((void *)rio_base);
err6:
	iounmap((void *)io_base);
err5:

err9:
	cdev_del(my_cdev);
err1:
	unregister_chrdev_region(devt, device_minor_count);
err0:
	return ret;
}

static int driver_remove(struct platform_device *pdev)
{
	printk("devtest: device_exit\n");

	free_irq(irq_key, NULL); 
	irq_enabled = 0;

	iounmap((void *)pads_base);
	iounmap((void *)rio_base);
	iounmap((void *)io_base);

	cdev_del(my_cdev);
	del_timer(&timer);
	unregister_chrdev_region(devt, device_minor_count);

	return 0;
}

static int driver_suspend(struct platform_device *pdev, pm_message_t pm)
{
	return 0;
}

static int driver_resume(struct platform_device *pdev)
{
	return 0;
}

static struct platform_driver my_platform_driver = {
	.probe          = driver_probe,
	.remove         = driver_remove,
	.suspend        = driver_suspend,
	.resume         = driver_resume,
	.driver         = {
		.name   = DEVICE_NAME,
		.owner  = THIS_MODULE,
		.of_match_table = my_hcsr04_of_match,
	},
};

static int __init platform_device_init(void)
{
	int ret;

	printk("devtest: platform_device_init\n");

	ret = platform_driver_register(&my_platform_driver);
	if(ret) {
		printk("platform_driver_register failed (ret=%d)\n", ret);
	}

	return ret;
}

static void __exit platform_device_exit(void)
{
	printk("devtest: platform_device_exit\n");

	platform_driver_unregister(&my_platform_driver);
}

module_init(platform_device_init);
module_exit(platform_device_exit);

MODULE_LICENSE("GPL");
