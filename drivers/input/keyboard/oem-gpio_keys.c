/*
 * This software is contributed or developed by KYOCERA Corporation.
 * (C) 2017 KYOCERA Corporation
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 and
 * only version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */
#define pr_fmt(fmt)	"%s: " fmt, __func__

#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/platform_device.h>
#include <linux/gpio_keys.h>

#define OEM_GPIO_KEYS_CMD_DEV_NAME "oem_gpiokeys_cmd"

#define FLIP_ENABLE  1
#define FLIP_DISABLE 0


static int oem_flip_enable = 1;
static int oem_flip_enable_ctrl(const char *val, struct kernel_param *kp)
{
	int ret;

	ret = param_set_int(val, kp);
	if (ret) {
		pr_err("error setting value %d\n", ret);
		return ret;
	}

	pr_err("oem_flip_enable = %d\n", oem_flip_enable );

	if (oem_flip_enable == FLIP_ENABLE)
	{
		oem_set_flip_enable_flg( true );
	}
	else if (oem_flip_enable == FLIP_DISABLE)
	{
		oem_set_flip_enable_flg( false );
	}

	return 0;
}

module_param_call(oem_flip_enable, oem_flip_enable_ctrl,
					param_get_uint, &oem_flip_enable, 0664);

static struct platform_driver oem_flip_ctrl_driver = {
	.driver		= {
			.name	= OEM_GPIO_KEYS_CMD_DEV_NAME,
			.owner	= THIS_MODULE,
	},
};

static int __init oem_flip_ctrl_init(void)
{
	return platform_driver_register(&oem_flip_ctrl_driver);
}

static void __exit oem_flip_ctrl_exit(void)
{
	platform_driver_unregister(&oem_flip_ctrl_driver);
}

late_initcall(oem_flip_ctrl_init);
module_exit(oem_flip_ctrl_exit);

MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("OEM gpio keys/flip control driver");
MODULE_VERSION("1.0");
MODULE_ALIAS("platform:" OEM_GPIO_KEYS_CMD_DEV_NAME);


