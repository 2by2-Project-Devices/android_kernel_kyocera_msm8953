// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * FCI FC8300 ISDB-T receiver on SPI
 *
 * Copyright(c) 2013 FCI Inc. All Rights Reserved
 */

#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/interrupt.h>
#include <linux/irq.h>
#include <linux/kfifo.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/poll.h>
#include <linux/regulator/consumer.h>
#include <linux/slab.h>
#include <linux/spi/spi.h>
#include <linux/uaccess.h>
#include <linux/vmalloc.h>

#include "fci_types.h"
#include "fc8300.h"
#include "fc8300_bb.h"
#include "fc8300_regs.h"
#include "fci_hal.h"
#include "fci_tun.h"

#define TS_PACKET		188
/* Holds 1seg for 10 seconds. Has to be a power of 2. */
#define TS_FIFO_SIZE		SZ_512K
#define RF_LOAD_UA		180

/*
 * The chip interrupts each time it has this many packets. The vendor value of
 * 320 suits full-seg. 1seg has 416 kbit/s at most and needs more than a
 * second to collect as many, which delays every channel change.
 */
static unsigned int oneseg_packets = 64;
module_param(oneseg_packets, uint, 0644);
MODULE_PARM_DESC(oneseg_packets, "1seg packets per interrupt, 8 to 320");

struct fc8300 {
	struct spi_device *spi;
	struct regulator *rf;
	struct gpio_desc *enable;
	struct gpio_desc *reset;
	struct miscdevice misc;
	unsigned long in_use;

	/* Protects the chip and the fields below */
	struct mutex lock;
	bool powered;
	bool ready;		/* INIT is done */
	bool selected;		/* TUNER_SELECT is done */
	bool streaming;
	u32 block;		/* bytes per interrupt */
	u8 *ts;

	/* Protects the FIFO. Taken inside of lock. */
	struct mutex fifo_lock;
	struct kfifo fifo;
	wait_queue_head_t wait;
};

static void fc8300_flush(struct fc8300 *d)
{
	mutex_lock(&d->fifo_lock);
	kfifo_reset(&d->fifo);
	mutex_unlock(&d->fifo_lock);
}

static int fc8300_power_on(struct fc8300 *d)
{
	int ret;

	if (d->powered)
		return 0;

	ret = regulator_enable(d->rf);
	if (ret)
		return ret;

	gpiod_set_value_cansleep(d->reset, 1);
	gpiod_set_value_cansleep(d->enable, 1);
	usleep_range(16000, 17000);
	gpiod_set_value_cansleep(d->reset, 0);
	usleep_range(5000, 6000);

	d->powered = true;
	enable_irq(d->spi->irq);

	return 0;
}

static void fc8300_power_off(struct fc8300 *d)
{
	if (!d->powered)
		return;

	/* The handler may be waiting for the lock, it checks powered then */
	disable_irq_nosync(d->spi->irq);
	d->powered = false;
	d->ready = false;
	d->selected = false;
	d->streaming = false;

	usleep_range(6000, 7000);
	gpiod_set_value_cansleep(d->reset, 1);
	usleep_range(6000, 7000);
	gpiod_set_value_cansleep(d->enable, 0);
	regulator_disable(d->rf);

	wake_up_interruptible(&d->wait);
}

/* The registers count in units of 2 bytes, and the chip interrupts at half */
static void fc8300_set_block(struct fc8300 *d, u32 packets)
{
	d->block = packets * TS_PACKET;
	bbm_word_write(d->spi, DIV_BROADCAST, BBM_BUF_TS0_START, TS0_BUF_START);
	bbm_word_write(d->spi, DIV_BROADCAST, BBM_BUF_TS0_END,
		       TS0_BUF_START + d->block - 1);
	bbm_word_write(d->spi, DIV_BROADCAST, BBM_BUF_TS0_THR,
		       d->block / 2 - 1);
}

static int fc8300_select(struct fc8300 *d, u32 product, u32 broadcast)
{
	bool oneseg = broadcast == ISDBT_1SEG;

	if (!d->ready)
		return -ENODEV;
	if (product != FC8300_TUNER || broadcast > ISDBT_CATV_1SEG)
		return -EINVAL;

	bbm_write(d->spi, DIV_BROADCAST, BBM_BUF_ENABLE, 0x00);
	fc8300_set_block(d, oneseg ? clamp(oneseg_packets, 8U, 320U) : 320);
	if (tuner_select(d->spi, DIV_BROADCAST, product, broadcast))
		return -EIO;
	d->selected = true;

	return 0;
}

static int fc8300_tune(struct fc8300 *d, u32 freq, u8 subch)
{
	u8 status;
	int ret;

	if (!d->selected)
		return -ENODEV;

	bbm_write(d->spi, DIV_BROADCAST, BBM_BUF_ENABLE, 0x00);
	ret = tuner_set_freq(d->spi, DIV_BROADCAST, freq, subch);

	/* Nothing of the previous channel may reach the reader */
	if (!bbm_read(d->spi, DIV_MASTER, BBM_BUF_STATUS_CLEAR, &status))
		bbm_write(d->spi, DIV_MASTER, BBM_BUF_STATUS_CLEAR, status);
	fc8300_flush(d);
	bbm_write(d->spi, DIV_BROADCAST, BBM_BUF_ENABLE, 0x01);

	return ret ? -EIO : 0;
}

static int fc8300_get_status(struct fc8300 *d, u32 *status)
{
	u8 detect, sync, cfs, valid;
	u16 tmcc;

	*status = 0;
	if (!d->selected)
		return -ENODEV;

	if (bbm_read(d->spi, DIV_MASTER, 0x3025, &detect) ||
	    bbm_read(d->spi, DIV_MASTER, 0x3026, &sync))
		return -EIO;

	if (detect & 0x01)
		*status |= ISDBT_STATUS_AGC_LOCK;

	/* The detection has finished */
	if (detect & 0x08)
		*status |= detect & 0x04 ? ISDBT_STATUS_OFDM :
					   ISDBT_STATUS_NO_OFDM;

	/* The coarse frequency search has finished */
	if (detect & 0x40) {
		if (bbm_read(d->spi, DIV_MASTER, 0x2023, &cfs))
			return -EIO;
		if (cfs & 0x01)
			*status |= ISDBT_STATUS_NO_OFDM;
	}

	if (sync & 0x02) {
		if (bbm_word_read(d->spi, DIV_MASTER, 0x4113, &tmcc) ||
		    bbm_read(d->spi, DIV_MASTER, 0x50c5, &valid))
			return -EIO;
		*status |= ISDBT_STATUS_TMCC_LOCK;
		if (tmcc & 0x0008)
			*status |= ISDBT_STATUS_PARTIAL;
		if (valid)
			*status |= ISDBT_STATUS_TS_VALID;
	}

	return 0;
}

static irqreturn_t fc8300_irq(int irq, void *data)
{
	struct fc8300 *d = data;
	u8 status;
	int i;

	mutex_lock(&d->lock);
	/* A block that completes during the first read raises no new edge */
	for (i = 0; i < 2 && d->selected; i++) {
		if (bbm_read(d->spi, DIV_MASTER, BBM_BUF_STATUS_CLEAR,
			     &status) || !status)
			break;
		bbm_write(d->spi, DIV_MASTER, BBM_BUF_STATUS_CLEAR, status);

		if (status != 0x01 ||
		    bbm_data(d->spi, DIV_MASTER, BBM_TS0_DATA, d->ts, d->block))
			continue;
		if (!d->streaming)
			continue;

		mutex_lock(&d->fifo_lock);
		if (kfifo_avail(&d->fifo) >= d->block)
			kfifo_in(&d->fifo, d->ts, d->block);
		else
			dev_warn_ratelimited(&d->spi->dev,
					     "nobody reads, dropping data\n");
		mutex_unlock(&d->fifo_lock);
		wake_up_interruptible(&d->wait);
	}
	mutex_unlock(&d->lock);

	return IRQ_HANDLED;
}

static int fc8300_open(struct inode *inode, struct file *filp)
{
	/* misc_open() has set this to the miscdevice */
	struct fc8300 *d = container_of(filp->private_data, struct fc8300,
					misc);

	if (test_and_set_bit(0, &d->in_use))
		return -EBUSY;

	fc8300_flush(d);
	filp->private_data = d;

	return nonseekable_open(inode, filp);
}

static int fc8300_release(struct inode *inode, struct file *filp)
{
	struct fc8300 *d = filp->private_data;

	mutex_lock(&d->lock);
	fc8300_power_off(d);
	mutex_unlock(&d->lock);
	clear_bit(0, &d->in_use);

	return 0;
}

static ssize_t fc8300_read(struct file *filp, char __user *buf, size_t count,
			   loff_t *pos)
{
	struct fc8300 *d = filp->private_data;
	unsigned int copied;
	int ret;

	count -= count % TS_PACKET;
	if (!count)
		return -EINVAL;

	if (kfifo_is_empty(&d->fifo) && READ_ONCE(d->streaming) &&
	    filp->f_flags & O_NONBLOCK)
		return -EAGAIN;

	ret = wait_event_interruptible(d->wait, !kfifo_is_empty(&d->fifo) ||
						!READ_ONCE(d->streaming));
	if (ret)
		return ret;

	mutex_lock(&d->fifo_lock);
	ret = kfifo_to_user(&d->fifo, buf, count, &copied);
	mutex_unlock(&d->fifo_lock);

	return ret ? ret : copied;
}

static __poll_t fc8300_poll(struct file *filp, poll_table *wait)
{
	struct fc8300 *d = filp->private_data;
	__poll_t mask = 0;

	poll_wait(filp, &d->wait, wait);
	if (!kfifo_is_empty(&d->fifo))
		mask |= EPOLLIN | EPOLLRDNORM;
	if (!READ_ONCE(d->streaming))
		mask |= EPOLLHUP;

	return mask;
}

static long fc8300_ioctl_locked(struct fc8300 *d, unsigned int cmd,
				struct ioctl_info *info)
{
	switch (cmd) {
	case IOCTL_ISDBT_POWER_ON:
		return fc8300_power_on(d);
	case IOCTL_ISDBT_POWER_OFF:
		fc8300_power_off(d);
		return 0;
	case IOCTL_ISDBT_INIT:
		if (!d->powered)
			return -ENODEV;
		if (fc8300_probe(d->spi, DIV_MASTER)) {
			dev_err(&d->spi->dev, "the chip does not answer\n");
			return -ENXIO;
		}
		if (fc8300_init(d->spi, DIV_BROADCAST))
			return -EIO;
		d->ready = true;
		return 0;
	case IOCTL_ISDBT_DEINIT:
		if (d->ready)
			fc8300_deinit(d->spi, DIV_BROADCAST);
		d->ready = false;
		d->selected = false;
		return 0;
	case IOCTL_ISDBT_TUNER_SELECT:
		return fc8300_select(d, info->buff[0], info->buff[1]);
	case IOCTL_ISDBT_TUNER_SET_FREQ:
		return fc8300_tune(d, info->buff[0], info->buff[1]);
	case IOCTL_ISDBT_TS_START:
		if (!d->selected)
			return -ENODEV;
		fc8300_flush(d);
		d->streaming = true;
		return 0;
	case IOCTL_ISDBT_TS_STOP:
		d->streaming = false;
		wake_up_interruptible(&d->wait);
		return 0;
	case IOCTL_ISDBT_TUNER_GET_RSSI:
		if (!d->selected)
			return -ENODEV;
		return tuner_get_rssi(d->spi, DIV_MASTER,
				      (s32 *)&info->buff[1]) ? -EIO : 0;
	case IOCTL_ISDBT_GET_STATUS:
		return fc8300_get_status(d, &info->size);
	default:
		return -ENOTTY;
	}
}

static long fc8300_ioctl(struct file *filp, unsigned int cmd, unsigned long arg)
{
	struct fc8300 *d = filp->private_data;
	void __user *user = (void __user *)arg;
	struct ioctl_info info = {};
	size_t size = _IOC_SIZE(cmd);
	long ret;

	if (size > sizeof(info))
		return -ENOTTY;
	if (_IOC_DIR(cmd) & _IOC_WRITE && copy_from_user(&info, user, size))
		return -EFAULT;

	mutex_lock(&d->lock);
	ret = fc8300_ioctl_locked(d, cmd, &info);
	mutex_unlock(&d->lock);

	if (!ret && _IOC_DIR(cmd) & _IOC_READ &&
	    copy_to_user(user, &info, size))
		return -EFAULT;

	return ret;
}

static const struct file_operations fc8300_fops = {
	.owner		= THIS_MODULE,
	.open		= fc8300_open,
	.release	= fc8300_release,
	.read		= fc8300_read,
	.poll		= fc8300_poll,
	.unlocked_ioctl	= fc8300_ioctl,
	.compat_ioctl	= fc8300_ioctl,
	.llseek		= no_llseek,
};

static int fc8300_spi_probe(struct spi_device *spi)
{
	struct device *dev = &spi->dev;
	struct fc8300 *d;
	u32 xtal;
	int ret;

	/* The register tables are built for one crystal */
	ret = of_property_read_u32(dev->of_node, "fci,xtal-khz", &xtal);
	if (ret || xtal != BBM_XTAL_FREQ) {
		dev_err(dev, "only a crystal of %d kHz is supported\n",
			BBM_XTAL_FREQ);
		return -EINVAL;
	}
	if (spi->irq <= 0)
		return dev_err_probe(dev, spi->irq ? spi->irq : -EINVAL,
				     "no interrupt\n");

	d = devm_kzalloc(dev, sizeof(*d), GFP_KERNEL);
	if (!d)
		return -ENOMEM;

	d->spi = spi;
	mutex_init(&d->lock);
	mutex_init(&d->fifo_lock);
	init_waitqueue_head(&d->wait);
	spi_set_drvdata(spi, d);

	d->rf = devm_regulator_get(dev, "rf");
	if (IS_ERR(d->rf))
		return dev_err_probe(dev, PTR_ERR(d->rf), "no RF supply\n");
	ret = regulator_set_load(d->rf, RF_LOAD_UA);
	if (ret < 0)
		return ret;

	d->enable = devm_gpiod_get_optional(dev, "enable", GPIOD_OUT_LOW);
	if (IS_ERR(d->enable))
		return dev_err_probe(dev, PTR_ERR(d->enable), "no enable GPIO\n");
	d->reset = devm_gpiod_get(dev, "reset", GPIOD_OUT_HIGH);
	if (IS_ERR(d->reset))
		return dev_err_probe(dev, PTR_ERR(d->reset), "no reset GPIO\n");

	ret = fc8300_spi_init(spi);
	if (ret)
		return ret;
	d->ts = devm_kmalloc(dev, FC8300_MAX_DATA, GFP_KERNEL);
	if (!d->ts)
		return -ENOMEM;

	/* Only while the chip has power */
	irq_set_status_flags(spi->irq, IRQ_NOAUTOEN);
	ret = devm_request_threaded_irq(dev, spi->irq, NULL, fc8300_irq,
					IRQF_TRIGGER_FALLING | IRQF_ONESHOT,
					"fc8300", d);
	if (ret)
		return ret;

	ret = kfifo_alloc(&d->fifo, TS_FIFO_SIZE, GFP_KERNEL);
	if (ret)
		return ret;

	d->misc.minor = MISC_DYNAMIC_MINOR;
	d->misc.name = "isdbt";
	d->misc.fops = &fc8300_fops;
	d->misc.parent = dev;
	ret = misc_register(&d->misc);
	if (ret)
		kfifo_free(&d->fifo);

	return ret;
}

static const struct of_device_id fc8300_of_match[] = {
	{ .compatible = "fci,fc8300" },
	{}
};
MODULE_DEVICE_TABLE(of, fc8300_of_match);

static struct spi_driver fc8300_driver = {
	.driver = {
		.name = "fc8300",
		.of_match_table = fc8300_of_match,
		/* An open file refers to the device */
		.suppress_bind_attrs = true,
	},
	.probe = fc8300_spi_probe,
};
builtin_driver(fc8300_driver, spi_register_driver);

MODULE_DESCRIPTION("FCI FC8300 ISDB-T receiver");
MODULE_LICENSE("Dual BSD/GPL");
