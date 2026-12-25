/*
 * This software is contributed or developed by KYOCERA Corporation.
 * (C) 2016-2018 KYOCERA Corporation
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 and
 * only version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

/*
 * Panel power sequencing of the KYT32 and KYT33 boards.
 *
 * Both have a GPIO that switches a panel supply, but at different points:
 *
 * KYT32: the 1.8 V MIPI supply comes after the DSI rails and before the
 *        DSI link. The panel has no reset GPIO and no other supply. Its
 *        backlight must stay off until the panel is initialized.
 * KYT33: the 3.3 V MIPI supply comes before all the other panel supplies.
 */

#define pr_fmt(fmt)	"%s: " fmt, __func__

#include <linux/delay.h>
#include <linux/gpio.h>
#include <linux/kc_led.h>
#include <linux/of_gpio.h>
#include <linux/workqueue.h>

#include "mdss_dsi.h"
#include "mdss_dsi_kyocera.h"

#ifdef CONFIG_MACH_KYOCERA_KYT32
#define KC_PANEL_GPIO_PROP	"kc,vmipi18-en-gpio"
#else
#define KC_PANEL_GPIO_PROP	"qcom,mipi_en_3v3"
#endif

static void mdss_dsi_kc_panel_supply(struct mdss_dsi_ctrl_pdata *ctrl, bool on)
{
	int rc;

	if (!gpio_is_valid(ctrl->kc_panel_gpio) || on == ctrl->kc_panel_gpio_on)
		return;

	if (on) {
		rc = gpio_request_one(ctrl->kc_panel_gpio, GPIOF_OUT_INIT_HIGH,
				"kc_panel_supply");
		if (rc) {
			pr_err("failed to request gpio %d, rc=%d\n",
				ctrl->kc_panel_gpio, rc);
			return;
		}
	} else {
		gpio_set_value(ctrl->kc_panel_gpio, 0);
		gpio_free(ctrl->kc_panel_gpio);
	}

	ctrl->kc_panel_gpio_on = on;
}

#ifdef CONFIG_MACH_KYOCERA_KYT32
static void mdss_dsi_kyt32_backlight_work(struct work_struct *work)
{
	kyt32_wled_set_lcd_power(true);
}

/* Called before the DSI link is started */
void mdss_dsi_kc_link_ready(struct mdss_dsi_ctrl_pdata *ctrl)
{
	struct dsi_shared_data *sdata = ctrl->shared_data;
	int i, rc;

	/*
	 * The clock manager would enable these together with the core clock,
	 * which is too late here. It skips them when core_power is set, and
	 * disables them with the core clock as usual.
	 */
	if (!ctrl->core_power) {
		for (i = DSI_CORE_PM; i < DSI_MAX_PM; i++) {
			if ((ctrl->ctrl_state & CTRL_STATE_DSI_ACTIVE) &&
			    !ctrl->panel_data.panel_info.cont_splash_enabled &&
			    i != DSI_CORE_PM)
				continue;
			rc = msm_mdss_enable_vreg(
				sdata->power_data[i].vreg_config,
				sdata->power_data[i].num_vreg, 1);
			if (rc)
				pr_err("failed to enable vregs for %s\n",
					__mdss_dsi_pm_name(i));
			else
				ctrl->core_power = true;
		}
	}

	if (!ctrl->kc_panel_gpio_on) {
		mdss_dsi_kc_panel_supply(ctrl, true);
		usleep_range(15000, 15100);
	}
}

/* Called when the DSI link is up, before the first command to the panel */
void mdss_dsi_kc_link_up(struct mdss_dsi_ctrl_pdata *ctrl)
{
	usleep_range(20000, 20100);
}

void mdss_dsi_kc_panel_power_on(struct mdss_dsi_ctrl_pdata *ctrl)
{
}

void mdss_dsi_kc_panel_power_off_prepare(struct mdss_dsi_ctrl_pdata *ctrl)
{
	usleep_range(15000, 15100);
}

void mdss_dsi_kc_panel_power_off_finish(struct mdss_dsi_ctrl_pdata *ctrl)
{
	usleep_range(80000, 80100);
	mdss_dsi_kc_panel_supply(ctrl, false);
	usleep_range(13000, 13100);
}

void mdss_dsi_kc_allow_backlight(struct mdss_dsi_ctrl_pdata *ctrl, bool allow)
{
	if (allow) {
		schedule_delayed_work(&ctrl->kc_backlight_work,
				msecs_to_jiffies(20));
	} else {
		cancel_delayed_work_sync(&ctrl->kc_backlight_work);
		kyt32_wled_set_lcd_power(false);
	}
}
#else /* CONFIG_MACH_KYOCERA_KYT33 */
void mdss_dsi_kc_link_ready(struct mdss_dsi_ctrl_pdata *ctrl)
{
}

void mdss_dsi_kc_link_up(struct mdss_dsi_ctrl_pdata *ctrl)
{
}

void mdss_dsi_kc_panel_power_on(struct mdss_dsi_ctrl_pdata *ctrl)
{
	mdss_dsi_kc_panel_supply(ctrl, true);
	usleep_range(10000, 10100);
}

void mdss_dsi_kc_panel_power_off_prepare(struct mdss_dsi_ctrl_pdata *ctrl)
{
	mdss_dsi_kc_panel_supply(ctrl, false);
	msleep(20);

	/* mdss_dsi_panel_reset() leaves the reset GPIO to this function */
	if (gpio_is_valid(ctrl->rst_gpio)) {
		gpio_set_value(ctrl->rst_gpio, 1);
		gpio_free(ctrl->rst_gpio);
	}
}

void mdss_dsi_kc_panel_power_off_finish(struct mdss_dsi_ctrl_pdata *ctrl)
{
}

void mdss_dsi_kc_allow_backlight(struct mdss_dsi_ctrl_pdata *ctrl, bool allow)
{
}
#endif

void mdss_dsi_kc_parse_dt(struct mdss_dsi_ctrl_pdata *ctrl,
		struct device_node *np)
{
	ctrl->kc_panel_gpio = of_get_named_gpio(np, KC_PANEL_GPIO_PROP, 0);
	if (!gpio_is_valid(ctrl->kc_panel_gpio))
		pr_err("%s is not specified\n", KC_PANEL_GPIO_PROP);

#ifdef CONFIG_MACH_KYOCERA_KYT32
	INIT_DELAYED_WORK(&ctrl->kc_backlight_work,
			mdss_dsi_kyt32_backlight_work);
#endif
}
