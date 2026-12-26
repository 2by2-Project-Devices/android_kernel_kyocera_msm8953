/*
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 and
 * only version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */
#ifndef __MSM8952_KYOCERA_H
#define __MSM8952_KYOCERA_H

#include <linux/platform_device.h>
#include <sound/soc.h>
#include <sound/soc-dapm.h>
#include <asoc/wcd-mbhc-v2.h>

#ifdef CONFIG_MACH_KYOCERA
int msm8952_kyocera_probe(struct platform_device *pdev,
			  struct wcd_mbhc_config *mbhc_cfg);
void msm8952_kyocera_dai_links(struct snd_soc_dai_link *links, int num);
int msm8952_kyocera_add_widgets(struct snd_soc_dapm_context *dapm);
void msm8952_kyocera_mbhc_cal(void *cal);
#else
static inline int msm8952_kyocera_probe(struct platform_device *pdev,
					struct wcd_mbhc_config *mbhc_cfg)
{
	return 0;
}

static inline void msm8952_kyocera_dai_links(struct snd_soc_dai_link *links,
					     int num)
{
}

static inline int msm8952_kyocera_add_widgets(struct snd_soc_dapm_context *dapm)
{
	return 0;
}

static inline void msm8952_kyocera_mbhc_cal(void *cal)
{
}
#endif

#endif
