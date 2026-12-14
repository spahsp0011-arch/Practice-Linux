#ifndef HCSR04TEST_H
#define HCSR04TEST_H

#include <linux/atomic.h>
#include <linux/cdev.h>
#include <linux/delay.h>
#include <linux/errno.h>
#include <linux/fs.h>
#include <linux/gpio.h>
#include <linux/gpio/consumer.h>
#include <linux/init.h>
#include <linux/interrupt.h>
#include <linux/ioport.h>
#include <linux/jiffies.h>
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/property.h>
#include <linux/pwm.h>
#include <linux/spinlock.h>
#include <linux/timer.h>
#include <linux/types.h>
#include <linux/uaccess.h>
#include <linux/version.h>
#include <linux/wait.h>
#include <asm/delay.h>
#include <asm/io.h>

#include "my_ioctl.h"

#define MAX_BUF 26

#define RP1_PERI_BASE		0x1f00000000UL
#define TRIG_GPIO		27
#define LED_R_GPIO		17
#define LED_G_GPIO		22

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
#define GPIO_BASE 569
#define GPIO_ECHO 20
#define DEVICE_NAME "my_hcsr04"

/* This driver currently builds as one source file. */
static unsigned int device_major = 120;
static unsigned int device_minor_start = 4;
static unsigned int device_minor_count = 1;
static dev_t devt;
static struct cdev *my_cdev;

static volatile unsigned long io_base;
static volatile unsigned long rio_base;
static volatile unsigned long pads_base;
#if CONF_REQUEST_MEM_REGION_EN
static struct resource *io_mem;
static struct resource *rio_mem;
static struct resource *pads_mem;
#endif

int irq_key;
static int irq_enabled = 0;
static int key_irq_enabled;

static resource_size_t io_phy_base;
static resource_size_t io_phy_size;
static resource_size_t rio_phy_base;
static resource_size_t rio_phy_size;
static resource_size_t pads_phy_base;
static resource_size_t pads_phy_size;
static int irq;

static DECLARE_WAIT_QUEUE_HEAD(my_waitqueue);
static DECLARE_WAIT_QUEUE_HEAD(key_waitqueue);
static DECLARE_WAIT_QUEUE_HEAD(lockout_waitqueue);
static int my_flag;
static int isr_count;
static unsigned int isr_key_count;
static int dist_us;
static struct timer_list timer;
static struct timer_list lockout_timer;
static atomic_t lockout_timer_expired = ATOMIC_INIT(0);
static int key_2sec_check;
static int key_pressed;
static DEFINE_SPINLOCK(key_state_lock);
static struct gpio_desc *key_gpio;
static struct pwm_device *buzzer_pwm;

#endif
