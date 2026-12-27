/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * Register access of the FC8300. The handle is the struct spi_device.
 *
 * Copyright(c) 2013 FCI Inc. All Rights Reserved
 */

#ifndef __FCI_HAL_H__
#define __FCI_HAL_H__

#include "fci_types.h"

struct spi_device;

/* The largest block that bbm_data() reads, see TS0_BUF_LENGTH */
#define FC8300_MAX_DATA		(188 * 320)

int fc8300_spi_init(struct spi_device *spi);

s32 bbm_read(HANDLE handle, DEVICEID devid, u16 addr, u8 *data);
s32 bbm_byte_read(HANDLE handle, DEVICEID devid, u16 addr, u8 *data);
s32 bbm_word_read(HANDLE handle, DEVICEID devid, u16 addr, u16 *data);
s32 bbm_long_read(HANDLE handle, DEVICEID devid, u16 addr, u32 *data);
s32 bbm_bulk_read(HANDLE handle, DEVICEID devid, u16 addr, u8 *data,
		  u16 length);
s32 bbm_write(HANDLE handle, DEVICEID devid, u16 addr, u8 data);
s32 bbm_byte_write(HANDLE handle, DEVICEID devid, u16 addr, u8 data);
s32 bbm_word_write(HANDLE handle, DEVICEID devid, u16 addr, u16 data);
s32 bbm_long_write(HANDLE handle, DEVICEID devid, u16 addr, u32 data);
s32 bbm_bulk_write(HANDLE handle, DEVICEID devid, u16 addr, u8 *data,
		   u16 length);
/* Reads from the data port of a buffer */
s32 bbm_data(HANDLE handle, DEVICEID devid, u16 addr, u8 *data, u32 length);

#endif /* __FCI_HAL_H__ */
