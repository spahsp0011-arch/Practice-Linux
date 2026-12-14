#include <linux/module.h>
#define INCLUDE_VERMAGIC
#include <linux/build-salt.h>
#include <linux/elfnote-lto.h>
#include <linux/export-internal.h>
#include <linux/vermagic.h>
#include <linux/compiler.h>

#ifdef CONFIG_UNWINDER_ORC
#include <asm/orc_header.h>
ORC_HEADER;
#endif

BUILD_SALT;
BUILD_LTO_INFO;

MODULE_INFO(vermagic, VERMAGIC_STRING);
MODULE_INFO(name, KBUILD_MODNAME);

__visible struct module __this_module
__section(".gnu.linkonce.this_module") = {
	.name = KBUILD_MODNAME,
	.init = init_module,
#ifdef CONFIG_MODULE_UNLOAD
	.exit = cleanup_module,
#endif
	.arch = MODULE_ARCH_INIT,
};

#ifdef CONFIG_RETPOLINE
MODULE_INFO(retpoline, "Y");
#endif



static const struct modversion_info ____versions[]
__used __section("__versions") = {
	{ 0x34db050b, "_raw_spin_lock_irqsave" },
	{ 0xd35cce70, "_raw_spin_unlock_irqrestore" },
	{ 0xdc0e4855, "timer_delete" },
	{ 0x15ba50a6, "jiffies" },
	{ 0xc38c83b8, "mod_timer" },
	{ 0x122c3a7e, "_printk" },
	{ 0xe2964344, "__wake_up" },
	{ 0xd44f612c, "__platform_driver_register" },
	{ 0xec09d16, "platform_driver_unregister" },
	{ 0xb43f9365, "ktime_get" },
	{ 0x82ee90dc, "timer_delete_sync" },
	{ 0x2cdc781, "pwm_apply_might_sleep" },
	{ 0x85300943, "pwm_put" },
	{ 0xedc03953, "iounmap" },
	{ 0x51ad2efc, "cdev_del" },
	{ 0x6091b333, "unregister_chrdev_region" },
	{ 0xc1514a3b, "free_irq" },
	{ 0xf0fdf6cb, "__stack_chk_fail" },
	{ 0xc3055d20, "usleep_range_state" },
	{ 0xfe487975, "init_wait_entry" },
	{ 0x1000e51, "schedule" },
	{ 0x8c26d495, "prepare_to_wait_event" },
	{ 0x92540fbf, "finish_wait" },
	{ 0x6cbbfc54, "__arch_copy_to_user" },
	{ 0x12a4e128, "__arch_copy_from_user" },
	{ 0x3fd78f3b, "register_chrdev_region" },
	{ 0x251e2fa3, "cdev_alloc" },
	{ 0xf5193ee8, "cdev_add" },
	{ 0xb2d45783, "platform_get_resource" },
	{ 0xbc091357, "platform_get_irq" },
	{ 0xaf56600a, "arm64_use_ng_mappings" },
	{ 0x40863ba1, "ioremap_prot" },
	{ 0x3b6216b5, "pwm_get" },
	{ 0xc6f46339, "init_timer_key" },
	{ 0x92d5838e, "request_threaded_irq" },
	{ 0x2ff415eb, "devm_gpiod_get" },
	{ 0x2c6697b9, "_dev_info" },
	{ 0x846d2c82, "_dev_err" },
	{ 0x126bac03, "module_layout" },
};

MODULE_INFO(depends, "");

MODULE_ALIAS("of:N*T*Cmy-hcsr04");
MODULE_ALIAS("of:N*T*Cmy-hcsr04C*");

MODULE_INFO(srcversion, "8DC14BDC81FB18D06ADA760");
