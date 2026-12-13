#include "hcsr04test.h"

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
			{
				unsigned long flags;

				spin_lock_irqsave(&key_state_lock, flags);
				data = key_2sec_check;
				key_2sec_check = 0;
				spin_unlock_irqrestore(&key_state_lock, flags);
			}
			if(copy_to_user((int *)arg, &data, sizeof(int))){
	
				return -EFAULT;
			}
		break;
		case MY_IOCTL_LOCK_ENTER_PASSWORD:
			atomic_set(&lockout_timer_expired, 0);
			mod_timer(&lockout_timer, jiffies + (60 * HZ));
			ret = wait_event_interruptible(lockout_waitqueue, atomic_read(&lockout_timer_expired) != 0);
			if(ret) {
				del_timer_sync(&lockout_timer);
				atomic_set(&lockout_timer_expired, 0);
				return -EINTR;
			}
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
	unsigned long flags;

	spin_lock_irqsave(&key_state_lock, flags);
	isr_key_count++;
	key_pressed = isr_key_count & 1;
	spin_unlock_irqrestore(&key_state_lock, flags);

	return IRQ_WAKE_THREAD;
}

irqreturn_t key_handler(int irq, void *dev_id)
{
	unsigned long flags;

	spin_lock_irqsave(&key_state_lock, flags);
	if(key_pressed) {
		key_2sec_check = 0;
		mod_timer(&timer, jiffies + (2 * HZ));
	}
	else {
		if(!key_2sec_check)
			del_timer(&timer);
	}
	spin_unlock_irqrestore(&key_state_lock, flags);

	return IRQ_HANDLED;
}

static void timer_handler(struct timer_list *timer)
{
	unsigned long flags;

	spin_lock_irqsave(&key_state_lock, flags);
	if(key_pressed)
		key_2sec_check = 1;
	spin_unlock_irqrestore(&key_state_lock, flags);
}

static void lockout_timer_handler(struct timer_list *timer)
{
	atomic_set(&lockout_timer_expired, 1);
	wake_up(&lockout_waitqueue);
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
	struct pwm_device *pwm;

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
		goto err_cdev;
	}
	io_phy_base = res->start;
	io_phy_size = res->end - res->start;

	res = platform_get_resource(pdev, IORESOURCE_MEM, 1);
	if (!res) {
		printk("devtest: can't allocate resource\n");
		ret = -ENODEV;
		goto err_cdev;
	}
	rio_phy_base = res->start;
	rio_phy_size = res->end - res->start;

	res = platform_get_resource(pdev, IORESOURCE_MEM, 2);
	if (!res) {
		printk("devtest: can't allocate resource\n");
		ret = -ENODEV;
		goto err_cdev;
	}
	pads_phy_base = res->start;
	pads_phy_size = res->end - res->start;

	irq = platform_get_irq(pdev, 0);
	if (irq <= 0) {
		printk("devtest: can't find IRQ\n");
		ret = -ENODEV;
		goto err_cdev;
	}

	io_base = (unsigned long)ioremap(io_phy_base, io_phy_size);
	if (io_base == 0) {
		printk("devtest: ioremap error\n");
		ret = -EIO;
		goto err_cdev;
	}

	rio_base = (unsigned long)ioremap(rio_phy_base, rio_phy_size);
	if (rio_base == 0) {
		printk("devtest: ioremap error\n");
		ret = -EIO;
		goto err_unmap_io;
	}

	pads_base = (unsigned long)ioremap(pads_phy_base, pads_phy_size);
	if (pads_base == 0) {
		printk("devtest: ioremap error\n");
		ret = -EIO;
		goto err_unmap_rio;
	}

	pwm = pwm_get(&pdev->dev, NULL);
	if(IS_ERR(pwm)) {
		ret = PTR_ERR(pwm);
		dev_err(&pdev->dev, "failed to get buzzer PWM: %d\n", ret);
		goto err_unmap_pads;
	}
	buzzer_pwm = pwm;
	buzzer_off();

	led_init();
	hcsr04_init();
	hcsr04_interrupt_init();
	timer_setup(&timer, timer_handler, 0);
	timer_setup(&lockout_timer, lockout_timer_handler, 0);
	atomic_set(&lockout_timer_expired, 0);

	ret = request_irq(irq, hcsr04_isr, 0, "hcsr04_int", NULL);
	if(ret) {
		printk("devtest: IRQ %d is not free\n", irq);
		goto err_timer;
	}
	irq_enabled = 1;
	printk("devtest: Echo IRQ %d is enabled\n", irq);

	key_gpio = devm_gpiod_get(&pdev->dev, "key", GPIOD_IN);
	if(IS_ERR(key_gpio)) {
		ret = PTR_ERR(key_gpio);
		dev_err(&pdev->dev, "failed to get key GPIO: %d\n", ret);
		goto err_echo_irq;
	}

	irq_key = gpiod_to_irq(key_gpio);
	if(irq_key < 0) {
		ret = irq_key;
		dev_err(&pdev->dev, "failed to map key GPIO to IRQ: %d\n", ret);
		goto err_echo_irq;
	}

	ret = request_threaded_irq(irq_key, key_isr, key_handler,
			IRQF_TRIGGER_RISING | IRQF_TRIGGER_FALLING | IRQF_ONESHOT,
			"key_int", pdev);
	if(ret) {
		dev_err(&pdev->dev, "failed to request key IRQ %d: %d\n", irq_key, ret);
		goto err_echo_irq;
	}
	key_irq_enabled = 1;

	return 0;

err_echo_irq:
	free_irq(irq, NULL);
	irq_enabled = 0;
err_timer:
	del_timer_sync(&timer);
	del_timer_sync(&lockout_timer);
	buzzer_release();
err_unmap_pads:
	iounmap((void *)pads_base);
err_unmap_rio:
	iounmap((void *)rio_base);
err_unmap_io:
	iounmap((void *)io_base);
err_cdev:
	cdev_del(my_cdev);
err1:
	unregister_chrdev_region(devt, device_minor_count);
err0:
	return ret;
}

static int driver_remove(struct platform_device *pdev)
{
	printk("devtest: device_exit\n");

	if(key_irq_enabled) {
		free_irq(irq_key, pdev);
		key_irq_enabled = 0;
	}
	if(irq_enabled) {
		free_irq(irq, NULL);
		irq_enabled = 0;
	}
	atomic_set(&lockout_timer_expired, 1);
	wake_up(&lockout_waitqueue);
	del_timer_sync(&timer);
	del_timer_sync(&lockout_timer);
	buzzer_release();

	iounmap((void *)pads_base);
	iounmap((void *)rio_base);
	iounmap((void *)io_base);

	cdev_del(my_cdev);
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
