/*
 * This software is contributed or developed by KYOCERA Corporation.
 * (C) 2016 KYOCERA Corporation
*/
/* Copyright (c) 2012-2013, The Linux Foundation. All rights reserved.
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

#define pr_fmt(fmt) "mdm_led: " fmt

#include <linux/delay.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/rpmsg.h>
#include <linux/slab.h>
#include <linux/workqueue.h>

#include "leds-msm-mdm.h"

#define MDM_LED_CHANNEL		"apr_ledex_svc"
#define MDM_LED_RETRY_MS	2000
#define MDM_LED_SEND_DELAY_MS	20

struct mdm_led_data {
	struct mdm_led mdm_led;
	struct delayed_work dwork;
	struct mutex lock;	/* protects the members below */
	struct tricolor_led_request request;
	bool request_valid;
	struct rpmsg_endpoint *ept;
};

/* The channel shows up whenever the modem starts, there is only one */
static struct mdm_led_data *mdm_led_data;

static void mdm_led_work(struct work_struct *work)
{
	struct mdm_led_data *data = container_of(work, struct mdm_led_data,
						 dwork.work);
	int rc = 0;

	mutex_lock(&data->lock);
	if (data->ept && data->request_valid) {
		rc = rpmsg_send(data->ept, &data->request,
				sizeof(data->request));
		msleep(MDM_LED_SEND_DELAY_MS);
	}
	mutex_unlock(&data->lock);

	if (rc) {
		pr_warn("failed to send the request, rc=%d\n", rc);
		schedule_delayed_work(&data->dwork,
				      msecs_to_jiffies(MDM_LED_RETRY_MS));
	}
}

static int mdm_led_rpmsg_probe(struct rpmsg_device *rpdev)
{
	struct mdm_led_data *data = mdm_led_data;

	mutex_lock(&data->lock);
	data->ept = rpdev->ept;
	mutex_unlock(&data->lock);

	/* A restarted modem has forgotten the last request */
	schedule_delayed_work(&data->dwork, 0);

	return 0;
}

static void mdm_led_rpmsg_remove(struct rpmsg_device *rpdev)
{
	struct mdm_led_data *data = mdm_led_data;

	mutex_lock(&data->lock);
	data->ept = NULL;
	mutex_unlock(&data->lock);
}

static int mdm_led_rpmsg_callback(struct rpmsg_device *rpdev, void *buf,
				  int len, void *priv, u32 addr)
{
	return 0;
}

static const struct rpmsg_device_id mdm_led_rpmsg_match[] = {
	{ MDM_LED_CHANNEL },
	{ }
};

static struct rpmsg_driver mdm_led_rpmsg_driver = {
	.probe = mdm_led_rpmsg_probe,
	.remove = mdm_led_rpmsg_remove,
	.callback = mdm_led_rpmsg_callback,
	.id_table = mdm_led_rpmsg_match,
	.drv = {
		.name = "leds-msm-mdm",
	},
};

static int mdm_led_confirm_open(struct mdm_led *mdm_led)
{
	struct mdm_led_data *data = container_of(mdm_led, struct mdm_led_data,
						 mdm_led);
	bool open;

	mutex_lock(&data->lock);
	open = data->ept;
	mutex_unlock(&data->lock);

	return open;
}

static int mdm_led_send_request(struct mdm_led *mdm_led,
				struct tricolor_led_request *request)
{
	struct mdm_led_data *data = container_of(mdm_led, struct mdm_led_data,
						 mdm_led);

	mutex_lock(&data->lock);
	data->request = *request;
	data->request_valid = true;
	mutex_unlock(&data->lock);

	mod_delayed_work(system_wq, &data->dwork, 0);

	return 0;
}

struct mdm_led *mdm_led_create(void)
{
	struct mdm_led_data *data;

	if (mdm_led_data)
		return NULL;

	data = kzalloc(sizeof(*data), GFP_KERNEL);
	if (!data)
		return NULL;

	data->mdm_led.send_request_fn = mdm_led_send_request;
	data->mdm_led.confirm_open_fn = mdm_led_confirm_open;
	mutex_init(&data->lock);
	INIT_DELAYED_WORK(&data->dwork, mdm_led_work);

	mdm_led_data = data;
	if (register_rpmsg_driver(&mdm_led_rpmsg_driver)) {
		mdm_led_data = NULL;
		kfree(data);
		return NULL;
	}

	return &data->mdm_led;
}

void mdm_led_destroy(struct mdm_led *mdm_led)
{
	struct mdm_led_data *data = container_of(mdm_led, struct mdm_led_data,
						 mdm_led);

	unregister_rpmsg_driver(&mdm_led_rpmsg_driver);
	cancel_delayed_work_sync(&data->dwork);
	mdm_led_data = NULL;
	kfree(data);
}
