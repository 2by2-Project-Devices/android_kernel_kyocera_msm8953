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

#ifndef MDSS_DSI_KYOCERA_H
#define MDSS_DSI_KYOCERA_H

struct device_node;
struct mdss_dsi_ctrl_pdata;

#ifdef CONFIG_MACH_KYOCERA
void mdss_dsi_kc_parse_dt(struct mdss_dsi_ctrl_pdata *ctrl,
		struct device_node *np);
void mdss_dsi_kc_panel_power_on(struct mdss_dsi_ctrl_pdata *ctrl);
void mdss_dsi_kc_panel_power_off_prepare(struct mdss_dsi_ctrl_pdata *ctrl);
void mdss_dsi_kc_panel_power_off_finish(struct mdss_dsi_ctrl_pdata *ctrl);
void mdss_dsi_kc_link_ready(struct mdss_dsi_ctrl_pdata *ctrl);
void mdss_dsi_kc_link_up(struct mdss_dsi_ctrl_pdata *ctrl);
void mdss_dsi_kc_allow_backlight(struct mdss_dsi_ctrl_pdata *ctrl, bool allow);
#else
static inline void mdss_dsi_kc_parse_dt(struct mdss_dsi_ctrl_pdata *ctrl,
		struct device_node *np) { }
static inline void mdss_dsi_kc_panel_power_on(
		struct mdss_dsi_ctrl_pdata *ctrl) { }
static inline void mdss_dsi_kc_panel_power_off_prepare(
		struct mdss_dsi_ctrl_pdata *ctrl) { }
static inline void mdss_dsi_kc_panel_power_off_finish(
		struct mdss_dsi_ctrl_pdata *ctrl) { }
static inline void mdss_dsi_kc_link_ready(struct mdss_dsi_ctrl_pdata *ctrl) { }
static inline void mdss_dsi_kc_link_up(struct mdss_dsi_ctrl_pdata *ctrl) { }
static inline void mdss_dsi_kc_allow_backlight(
		struct mdss_dsi_ctrl_pdata *ctrl, bool allow) { }
#endif

#endif /* MDSS_DSI_KYOCERA_H */
