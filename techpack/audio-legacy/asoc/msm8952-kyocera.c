/*
 * This software is contributed or developed by KYOCERA Corporation.
 * (C) 2018 KYOCERA Corporation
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
#include <linux/delay.h>
#include <linux/gpio.h>
#include <linux/input.h>
#include <linux/kernel.h>
#include <linux/of_gpio.h>
#include <sound/soc.h>
#include "msm-pcm-routing-v2.h"
#include "msm8952-kyocera.h"

/* Time the receiver amplifier needs before it can take a signal */
#define RCV_AMP_ON_DELAY_US	15000

static int rcv_amp_gpio = -EINVAL;
static int hs_ant_gpio = -EINVAL;

/*
 * Upper limits of the headset buttons in mV. The headset has three of them,
 * the remaining comparators repeat the last limit.
 */
static const u16 btn_mv[] = {
#ifdef CONFIG_MACH_KYOCERA_KYT32
	275, 387, 537, 537, 537,
#else
	187, 362, 675, 675, 675,
#endif
};

static int rcv_amp_event(struct snd_soc_dapm_widget *w,
			 struct snd_kcontrol *k, int event)
{
	if (SND_SOC_DAPM_EVENT_ON(event)) {
		gpio_set_value_cansleep(rcv_amp_gpio, 1);
		usleep_range(RCV_AMP_ON_DELAY_US, RCV_AMP_ON_DELAY_US + 500);
	} else {
		gpio_set_value_cansleep(rcv_amp_gpio, 0);
	}

	return 0;
}

static const struct snd_soc_dapm_widget rcv_amp_widgets[] = {
	SND_SOC_DAPM_SPK("Rcv amp", rcv_amp_event),
};

/* The headset cable is the TV antenna while it is plugged in */
static void hs_ant_select(bool inserted)
{
	gpio_set_value_cansleep(hs_ant_gpio, inserted);
}

static int kyocera_request_gpio(struct device *dev, const char *prop,
				const char *label, int *gpio)
{
	int ret;

	ret = of_get_named_gpio(dev->of_node, prop, 0);
	if (ret == -EPROBE_DEFER)
		return ret;
	if (!gpio_is_valid(ret))
		return 0;

	*gpio = ret;
	ret = devm_gpio_request_one(dev, *gpio, GPIOF_OUT_INIT_LOW, label);
	if (ret) {
		dev_err(dev, "%s: cannot get gpio %d: %d\n", prop, *gpio, ret);
		*gpio = -EINVAL;
	}

	return ret;
}

int msm8952_kyocera_probe(struct platform_device *pdev,
			  struct wcd_mbhc_config *mbhc_cfg)
{
	int ret;

	ret = kyocera_request_gpio(&pdev->dev, "kc,rcv-amp-gpio-ctrl",
				   "RECEIVER_AMP_ON", &rcv_amp_gpio);
	if (ret)
		return ret;

	ret = kyocera_request_gpio(&pdev->dev, "kc,hs-ant-sel-gpio",
				   "ANT_SEL", &hs_ant_gpio);
	if (ret)
		return ret;

	mbhc_cfg->key_code[0] = KEY_MEDIA;
	mbhc_cfg->key_code[1] = KEY_VOLUMEUP;
	mbhc_cfg->key_code[2] = KEY_VOLUMEDOWN;
	mbhc_cfg->key_code[3] = 0;
	if (gpio_is_valid(hs_ant_gpio))
		mbhc_cfg->plug_event = hs_ant_select;

	return 0;
}

/* The speaker of KYT33 is behind a TFA9888 on the quaternary MI2S */
void msm8952_kyocera_dai_links(struct snd_soc_dai_link *links, int num)
{
	int i;

	if (!IS_ENABLED(CONFIG_MACH_KYOCERA_KYT33))
		return;

	for (i = 0; i < num; i++) {
		if (links[i].id != MSM_BACKEND_DAI_QUATERNARY_MI2S_RX ||
		    !links[i].no_pcm)
			continue;

		links[i].codec_name = "tfa98xx.5-0034";
		links[i].codec_dai_name = "tfa98xx-aif-5-34";
	}
}

int msm8952_kyocera_add_widgets(struct snd_soc_dapm_context *dapm)
{
	int ret;

	if (!gpio_is_valid(rcv_amp_gpio))
		return 0;

	ret = snd_soc_dapm_new_controls(dapm, rcv_amp_widgets,
					ARRAY_SIZE(rcv_amp_widgets));
	if (ret)
		return ret;

	/* Behind EAR this is the endpoint which keeps a call up in suspend */
	return snd_soc_dapm_ignore_suspend(dapm, "Rcv amp");
}

void msm8952_kyocera_mbhc_cal(void *cal)
{
	struct wcd_mbhc_btn_detect_cfg *btn_cfg = WCD_MBHC_CAL_BTN_DET_PTR(cal);
	s16 *btn_low = btn_cfg->_v_btn_low;
	s16 *btn_high = btn_low + btn_cfg->num_btn;
	int i;

	WCD_MBHC_CAL_PLUG_TYPE_PTR(cal)->v_hs_max = 1700;

	for (i = 0; i < ARRAY_SIZE(btn_mv); i++) {
		btn_low[i] = btn_mv[i];
		btn_high[i] = btn_mv[i];
	}
}
