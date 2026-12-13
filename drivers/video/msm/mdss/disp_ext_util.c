/*
 * This software is contributed or developed by KYOCERA Corporation.
 * (C) 2012 KYOCERA Corporation
 * (C) 2013 KYOCERA Corporation
 * (C) 2014 KYOCERA Corporation
 * (C) 2015 KYOCERA Corporation
 * (C) 2016 KYOCERA Corporation
 * (C) 2017 KYOCERA Corporation
 * (C) 2018 KYOCERA Corporation
 *
 * drivers/video/msm/mdss/disp_ext_util.c
 *
 * Copyright (c) 2008-2012, Code Aurora Forum. All rights reserved.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 and
 * only version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA
 * 02110-1301, USA.
 *
*/
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/kernel.h>
#include <linux/msm_mdp.h>
#include "disp_ext.h"
#include "mdss_dsi.h"
#include "mdss_mdp.h"

#define KFBM_DISABLE 0
#define KFBM_ENABLE  1
static int kfbm_stat = KFBM_DISABLE;
static int fb_dm_flag = 0;

enum {
	DISP_EXT_SRE_OFF,
	DISP_EXT_SRE_WEAK,
	DISP_EXT_SRE_MEDIUM,
	DISP_EXT_SRE_STRONG,
};

void disp_ext_set_dmflag(int dmflag)
{
	fb_dm_flag = dmflag;
}

int disp_ext_is_invalid()
{
	if (fb_dm_flag != 0 && strcmp(current->comm, "kdispdiag") != 0) {
		return 1;
	} else {
		return 0;
	}
}

#ifdef CONFIG_DISP_EXT_PROPERTY
static void update_dsi_cmd(struct dsi_panel_cmds *cmds,
	uint8_t dtype, uint8_t cmd_addr, uint8_t *data, int len)
{
	int i;

	for (i = cmds->cmd_cnt - 1; i >= 0; i--) {
		if (cmds->cmds[i].dchdr.dtype == dtype
		&& cmds->cmds[i].payload[0] == cmd_addr) {
			if (cmds->cmds[i].dchdr.dlen == 1 + len) {
				DISP_LOCAL_LOG_EMERG("%s: %02x found at %d\n", __func__, cmd_addr, i);
				memcpy(&cmds->cmds[i].payload[1], data, len);
				break;
			}
		}
	}
}
#endif /* CONFIG_DISP_EXT_PROPERTY */

#ifdef CONFIG_DISP_EXT_PROPERTY

#define GAMMA_P_ADDR 0xA0
#define GAMMA_N_ADDR 0xC0

void disp_ext_util_set_kcjprop(struct mdss_panel_data *pdata
                                       , struct fb_kcjprop_data* kcjprop_data)
{
	struct mdss_dsi_ctrl_pdata *ctrl = NULL;
	int i;

	DISP_LOCAL_LOG_EMERG("DISP disp_ext_util_set_kcjprop S\n");

	ctrl = container_of(pdata, struct mdss_dsi_ctrl_pdata, panel_data);

	if (kcjprop_data->rw_display_gamma_valid == 0) {
		if (kcjprop_data->rw_display_gamma_normal_on_off) {
			for (i = 0; i < MSMFB_GAMMA_KCJPROP_DATA_NUM; i++) {
				update_dsi_cmd(&ctrl->on_cmds, DTYPE_DCS_WRITE1, GAMMA_P_ADDR + i,
					&kcjprop_data->rw_display_gamma_gmct22_p[i], 1);
				update_dsi_cmd(&ctrl->on_cmds, DTYPE_DCS_WRITE1, GAMMA_N_ADDR + i,
					&kcjprop_data->rw_display_gamma_gmct22_n[i], 1);
			}
			DISP_LOCAL_LOG_EMERG("%s:gamma ext set\n", __func__);
		}
	}

	if (kcjprop_data->rw_display_cabc_valid == 0) {
		if (kcjprop_data->rw_display_cabc != 0xFF) {
#ifdef CONFIG_DISP_EXT_SRE
			ctrl->current_cabc = kcjprop_data->rw_display_cabc;
#endif /* CONFIG_DISP_EXT_SRE */
			update_dsi_cmd(&ctrl->on_cmds, DTYPE_DCS_WRITE1, 0x55,
				&kcjprop_data->rw_display_cabc, 1);
			DISP_LOCAL_LOG_EMERG("%s:cabc ext set\n", __func__);
		}
	}

#ifdef CONFIG_DISP_EXT_DIAG
	if (kcjprop_data->rw_display_mipi_err_valid == 0) {
		if (kcjprop_data->rw_display_mipi_err == 1){
			disp_ext_diag_set_mipi_err_chk(1);
			DISP_LOCAL_LOG_EMERG("%s:mipi_err_chk_flg ON\n", __func__);
		} else if (kcjprop_data->rw_display_mipi_err == 0){
			disp_ext_diag_set_mipi_err_chk(0);
			DISP_LOCAL_LOG_EMERG("%s:mipi_err_chk_flg OFF\n", __func__);
		} else {
			DISP_LOCAL_LOG_EMERG("%s:rw_display_mipi_err invalid value \n", __func__);
		}
	}
#endif /* CONFIG_DISP_EXT_DIAG */

	DISP_LOCAL_LOG_EMERG("DISP disp_ext_util_set_kcjprop E\n");
}
#endif /* CONFIG_DISP_EXT_PROPERTY */

#ifdef CONFIG_DISP_EXT_SRE

int disp_ext_sre(struct mdss_dsi_ctrl_pdata *ctrl, unsigned int mode)
{
	struct dsi_panel_cmds *sre_cmds;

	pr_debug("%s+: mode=%d\n", __func__, mode);

	if(!ctrl->panel_data.panel_info.sre_mode_enabled){
		pr_debug("%s: Mode does not support SRE\n", __func__);
		return 0;
	}
	if (mode > ctrl->sre_mode_max) {
		pr_err("%s: invalid mode=%d\n", __func__, mode);
		return -EINVAL;
	}

	if (mode == ctrl->current_sre_mode) {
		pr_notice("%s: mode is already %u\n", __func__, mode);
		return 0;
	}

	switch(mode){
		case DISP_EXT_SRE_STRONG:
			sre_cmds = &ctrl->sre_str_cmds;
			break;
		case DISP_EXT_SRE_MEDIUM:
			sre_cmds = &ctrl->sre_med_cmds;
			break;
		case DISP_EXT_SRE_WEAK:
			sre_cmds = &ctrl->sre_weak_cmds;
			break;
		case DISP_EXT_SRE_OFF:
			sre_cmds = &ctrl->sre_off_cmds;
			break;
		default:
			pr_err("%s: invalid mode=%d\n", __func__, mode);
			return -EINVAL;
	}

	if (!sre_cmds->cmd_cnt){
		pr_err("%s: No setting SRE params\n", __func__);
		return 0;
	}

	mdss_dsi_panel_cmds_send(ctrl, sre_cmds, CMD_REQ_COMMIT);
	ctrl->current_sre_mode = mode;

	pr_debug("%s-: mode=%d\n", __func__, mode);
	return 0;
}

int disp_ext_get_sre_value(struct msm_fb_data_type *mfd)
{
	struct mdss_mdp_ctl *mdp_ctl = NULL;
	struct mdss_panel_data *pdata = NULL;
	struct mdss_dsi_ctrl_pdata *ctrl = NULL;

	mdp_ctl = mfd_to_ctl(mfd);
	if (!mdp_ctl) {
		pr_err("%s: mdp_ctl is null\n", __func__);
		return -EFAULT;
	}
	pdata = dev_get_platdata(&mfd->pdev->dev);
	if (!pdata) {
		pr_err("%s: pdata is null\n", __func__);
		return -EFAULT;
	}
	ctrl = container_of(pdata, struct mdss_dsi_ctrl_pdata, panel_data);
	if (!ctrl) {
		pr_err("%s: ctrl is null\n", __func__);
		return -EFAULT;
	}

	return ctrl->current_sre_mode;
}
#endif /* CONFIG_DISP_EXT_SRE */

int disp_ext_otp_check_value(void)
{
	return 0;
}

static int disp_ext_set_status_kfbm_enable(char *buf)
{
	if (strcmp(buf, "kcfactory") == 0)
	{
		kfbm_stat = KFBM_ENABLE;
	}
	return 0;
}
early_param("androidboot.mode", disp_ext_set_status_kfbm_enable);

int disp_ext_is_invalid_all(void)
{
#ifdef CONFIG_DISP_EXT_BOARD
	int panel_detect;

	panel_detect = disp_ext_board_get_panel_detect();

	if ((kfbm_stat == KFBM_ENABLE) && (panel_detect == -1)) {
		return 1;
	}
#endif /* CONFIG_DISP_EXT_BOARD */

	return 0;
}

void disp_ext_print_dsi_state(struct msm_fb_data_type *mfd)
{
	struct mdss_panel_data *pdata;
	struct mdss_dsi_ctrl_pdata *ctrl_pdata = NULL;

	pdata = dev_get_platdata(&mfd->pdev->dev);
	ctrl_pdata = container_of(pdata, struct mdss_dsi_ctrl_pdata, panel_data);

	pr_notice("mdss_dsi_ctrl_pdata.ctrl_state: %X\n", ctrl_pdata->ctrl_state);
}

#ifdef CONFIG_DISP_EXT_SRE
int disp_ext_parse_sre_params(struct device_node *np,
	struct mdss_dsi_ctrl_pdata *ctrl)
{
	int rc;
	struct mdss_panel_info *pinfo = &ctrl->panel_data.panel_info;

	ctrl->current_sre_mode = 0;
	ctrl->user_sre_mode = 0;

	if (!np || !ctrl) {
		pr_err("%s: Invalid arguments\n", __func__);
		return -ENODEV;
	}

	pinfo->sre_mode_enabled = of_property_read_bool(np,
		"kc,sre-mode-enabled");
	if (!pinfo->sre_mode_enabled) {
		pr_err("%s: Mode does not support SRE\n", __func__);
		return 0;
	}

	rc = mdss_dsi_parse_dcs_cmds(np, &ctrl->sre_str_cmds,
		"kc,sre-mode-strong-command", "kc,sre-mode-command-state");
	if (rc) {
		pr_err("%s: command parse failed\n", __func__);
		goto read_error;
	}
	rc = mdss_dsi_parse_dcs_cmds(np, &ctrl->sre_med_cmds,
		"kc,sre-mode-medium-command", "kc,sre-mode-command-state");
	if (rc) {
		pr_err("%s: command parse failed\n", __func__);
		goto read_error;
	}
	rc = mdss_dsi_parse_dcs_cmds(np, &ctrl->sre_weak_cmds,
		"kc,sre-mode-weak-command", "kc,sre-mode-command-state");
	if (rc) {
		pr_err("%s: command parse failed\n", __func__);
		goto read_error;
	}
	rc = mdss_dsi_parse_dcs_cmds(np, &ctrl->sre_off_cmds,
		"kc,sre-mode-off-command", "kc,sre-mode-command-state");
	if (rc) {
		pr_err("%s: command parse failed\n", __func__);
		goto read_error;
	}
	rc = of_property_read_u32(np,
		"kc,sre-mode-max", &ctrl->sre_mode_max);
	if (rc) {
		pr_err("%s: sre mode max parse failed\n", __func__);
		goto read_error;
	}

	pr_debug("%s: max=%u\n", __func__, ctrl->sre_mode_max);

	return 0;
read_error:
	pinfo->sre_mode_enabled = 0;
	return -EINVAL;
}
#endif /* CONFIG_DISP_EXT_SRE */
