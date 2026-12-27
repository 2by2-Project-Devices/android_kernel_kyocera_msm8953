// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * Register access of the FC8300 over SPI
 *
 * Copyright(c) 2013 FCI Inc. All Rights Reserved
 */

#include <linux/device.h>
#include <linux/mutex.h>
#include <linux/slab.h>
#include <linux/spi/spi.h>

#include "fci_hal.h"

#define SPI_THR			0x30
#define SPI_READ		0x40
#define SPI_WRITE		0x00
#define SPI_AINC		0x80

/* Address, command and length go before the data */
#define SPI_HEADER		4

/*
 * The controller maps these for DMA. A transfer is full duplex, the chip
 * ignores what is sent while it answers, so both have to be as long as the
 * longest answer.
 */
static u8 *tx_buf;
static u8 *rx_buf;
static DEFINE_MUTEX(spi_lock);

int fc8300_spi_init(struct spi_device *spi)
{
	tx_buf = devm_kzalloc(&spi->dev, SPI_HEADER + FC8300_MAX_DATA,
			      GFP_KERNEL);
	rx_buf = devm_kzalloc(&spi->dev, SPI_HEADER + FC8300_MAX_DATA,
			      GFP_KERNEL);
	if (!tx_buf || !rx_buf)
		return -ENOMEM;

	spi->bits_per_word = 8;
	spi->mode = SPI_MODE_0;

	return spi_setup(spi);
}

/* Sends data if there is any, otherwise reads into the receive buffer */
static int fc8300_spi_transfer(struct spi_device *spi, DEVICEID devid,
			       u16 addr, u8 command, const void *data,
			       u32 length)
{
	struct spi_transfer x = {
		.tx_buf = tx_buf,
		.rx_buf = rx_buf,
		.len = SPI_HEADER + length,
	};
	int ret;

	lockdep_assert_held(&spi_lock);

	if (length > FC8300_MAX_DATA)
		return -EINVAL;

	tx_buf[0] = addr & 0xff;
	tx_buf[1] = addr >> 8;
	tx_buf[2] = command | (devid & 0x0f);
	tx_buf[3] = length & 0xff;
	if (data)
		memcpy(tx_buf + SPI_HEADER, data, length);

	ret = spi_sync_transfer(spi, &x, 1);
	if (ret)
		dev_err_ratelimited(&spi->dev, "access to 0x%04x failed: %d\n",
				    addr, ret);

	return ret;
}

static s32 fc8300_spi_read(HANDLE handle, DEVICEID devid, u16 addr, u8 command,
			   void *data, u32 length)
{
	int ret;

	mutex_lock(&spi_lock);
	ret = fc8300_spi_transfer(handle, devid, addr, SPI_READ | command,
				  NULL, length);
	if (ret)
		memset(data, 0, length);
	else
		memcpy(data, rx_buf + SPI_HEADER, length);
	mutex_unlock(&spi_lock);

	return ret ? BBM_E_BB_READ : BBM_OK;
}

static s32 fc8300_spi_write(HANDLE handle, DEVICEID devid, u16 addr, u8 command,
			    const void *data, u32 length)
{
	int ret;

	mutex_lock(&spi_lock);
	ret = fc8300_spi_transfer(handle, devid, addr, SPI_WRITE | command,
				  data, length);
	mutex_unlock(&spi_lock);

	return ret ? BBM_E_BB_WRITE : BBM_OK;
}

s32 bbm_read(HANDLE handle, DEVICEID devid, u16 addr, u8 *data)
{
	return fc8300_spi_read(handle, devid, addr, 0, data, 1);
}

s32 bbm_byte_read(HANDLE handle, DEVICEID devid, u16 addr, u8 *data)
{
	return fc8300_spi_read(handle, devid, addr, 0, data, 1);
}

s32 bbm_word_read(HANDLE handle, DEVICEID devid, u16 addr, u16 *data)
{
	return fc8300_spi_read(handle, devid, addr, SPI_AINC, data, 2);
}

s32 bbm_long_read(HANDLE handle, DEVICEID devid, u16 addr, u32 *data)
{
	return fc8300_spi_read(handle, devid, addr, SPI_AINC, data, 4);
}

s32 bbm_bulk_read(HANDLE handle, DEVICEID devid, u16 addr, u8 *data, u16 length)
{
	return fc8300_spi_read(handle, devid, addr, SPI_AINC, data, length);
}

s32 bbm_write(HANDLE handle, DEVICEID devid, u16 addr, u8 data)
{
	return fc8300_spi_write(handle, devid, addr, 0, &data, 1);
}

s32 bbm_byte_write(HANDLE handle, DEVICEID devid, u16 addr, u8 data)
{
	return fc8300_spi_write(handle, devid, addr, 0, &data, 1);
}

s32 bbm_word_write(HANDLE handle, DEVICEID devid, u16 addr, u16 data)
{
	return fc8300_spi_write(handle, devid, addr, SPI_AINC, &data, 2);
}

s32 bbm_long_write(HANDLE handle, DEVICEID devid, u16 addr, u32 data)
{
	return fc8300_spi_write(handle, devid, addr, SPI_AINC, &data, 4);
}

s32 bbm_bulk_write(HANDLE handle, DEVICEID devid, u16 addr, u8 *data,
		   u16 length)
{
	return fc8300_spi_write(handle, devid, addr, SPI_AINC, data, length);
}

s32 bbm_data(HANDLE handle, DEVICEID devid, u16 addr, u8 *data, u32 length)
{
	return fc8300_spi_read(handle, devid, addr, SPI_THR, data, length);
}
