/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * User space interface of the FCI FC8300 ISDB-T receiver
 *
 * Copyright(c) 2013 FCI Inc. All Rights Reserved
 */

#ifndef __FC8300_H__
#define __FC8300_H__

#include <linux/ioctl.h>
#include <linux/types.h>

/*
 * The device node is /dev/isdbt. Commands up to 24 have the numbers and the
 * argument of the vendor driver. Commands from 64 are new.
 *
 * Order: POWER_ON, INIT, TUNER_SELECT, TUNER_SET_FREQ, TS_START, read().
 * read() returns whole transport stream packets of 188 bytes.
 */
struct ioctl_info {
	__u32 size;		/* unused */
	__u32 buff[128];
};

#define IOCTL_MAGIC	't'

#define IOCTL_ISDBT_INIT		_IO(IOCTL_MAGIC, 2)
#define IOCTL_ISDBT_DEINIT		_IO(IOCTL_MAGIC, 3)
/* buff: center frequency of the channel in kHz, center subchannel */
#define IOCTL_ISDBT_TUNER_SET_FREQ	_IOW(IOCTL_MAGIC, 14, struct ioctl_info)
/* buff: enum PRODUCT_TYPE, enum BROADCAST_TYPE */
#define IOCTL_ISDBT_TUNER_SELECT	_IOW(IOCTL_MAGIC, 15, struct ioctl_info)
#define IOCTL_ISDBT_TS_START		_IO(IOCTL_MAGIC, 18)
#define IOCTL_ISDBT_TS_STOP		_IO(IOCTL_MAGIC, 19)
/* buff: unused, returned RSSI in dBm */
#define IOCTL_ISDBT_TUNER_GET_RSSI	_IOWR(IOCTL_MAGIC, 20, struct ioctl_info)
#define IOCTL_ISDBT_POWER_ON		_IO(IOCTL_MAGIC, 23)
#define IOCTL_ISDBT_POWER_OFF		_IO(IOCTL_MAGIC, 24)

/* Returns the ISDBT_STATUS_* bits at this moment, without waiting for a lock */
#define IOCTL_ISDBT_GET_STATUS		_IOR(IOCTL_MAGIC, 64, __u32)

#define ISDBT_STATUS_AGC_LOCK		(1 << 0)
#define ISDBT_STATUS_OFDM		(1 << 1)	/* found a signal */
#define ISDBT_STATUS_NO_OFDM		(1 << 2)	/* there is no signal */
#define ISDBT_STATUS_TMCC_LOCK		(1 << 3)
#define ISDBT_STATUS_PARTIAL		(1 << 4)	/* carries 1seg */
#define ISDBT_STATUS_TS_VALID		(1 << 5)	/* error free packets */

#endif /* __FC8300_H__ */
