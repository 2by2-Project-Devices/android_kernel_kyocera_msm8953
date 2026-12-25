/*
 * Overheat protection for the USB connector of KYOCERA tablets
 *
 * A comparator next to the connector drives a GPIO when the connector gets
 * too hot. The charger has to stop drawing current then.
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

#include <linux/err.h>
#include <linux/gpio/consumer.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/pm.h>
#include <linux/pmic-voter.h>
#include <linux/workqueue.h>

#define USB_THERM_VOTER		"KC_USB_THERM_VOTER"

#define POLL_MS			5000
#define RESUME_POLL_MS		1000
#define DEBOUNCE_MS		100
#define DEBOUNCE_COUNT		2

struct kc_usb_therm {
	struct device		*dev;
	struct gpio_desc	*overheat_gpio;
	struct votable		*usb_suspend;
	struct votable		*dc_suspend;
	struct delayed_work	work;
	bool			overheat;
	int			count;
};

static void kc_usb_therm_apply(struct kc_usb_therm *chip, bool overheat)
{
	int rc;

	rc = vote(chip->usb_suspend, USB_THERM_VOTER, overheat, 0);
	if (rc < 0)
		dev_err(chip->dev, "Couldn't vote for USB suspend rc=%d\n",
			rc);

	rc = vote(chip->dc_suspend, USB_THERM_VOTER, overheat, 0);
	if (rc < 0)
		dev_err(chip->dev, "Couldn't vote for DC suspend rc=%d\n", rc);
}

static void kc_usb_therm_work(struct work_struct *work)
{
	struct kc_usb_therm *chip = container_of(to_delayed_work(work),
						 struct kc_usb_therm, work);
	unsigned int delay = POLL_MS;
	int val;

	val = gpiod_get_value_cansleep(chip->overheat_gpio);
	if (val < 0 || !!val == chip->overheat) {
		chip->count = 0;
	} else if (++chip->count < DEBOUNCE_COUNT) {
		delay = DEBOUNCE_MS;
	} else {
		chip->count = 0;
		chip->overheat = !!val;
		dev_warn(chip->dev, "USB connector %s, %s the input\n",
			 chip->overheat ? "overheated" : "cooled down",
			 chip->overheat ? "suspending" : "resuming");
		kc_usb_therm_apply(chip, chip->overheat);
	}

	schedule_delayed_work(&chip->work, msecs_to_jiffies(delay));
}

static int kc_usb_therm_probe(struct platform_device *pdev)
{
	struct kc_usb_therm *chip;

	chip = devm_kzalloc(&pdev->dev, sizeof(*chip), GFP_KERNEL);
	if (!chip)
		return -ENOMEM;

	chip->dev = &pdev->dev;

	/* The charger creates them */
	chip->usb_suspend = find_votable("USB_SUSPEND");
	chip->dc_suspend = find_votable("DC_SUSPEND");
	if (!chip->usb_suspend || !chip->dc_suspend)
		return -EPROBE_DEFER;

	chip->overheat_gpio = devm_gpiod_get(&pdev->dev, "overheat", GPIOD_IN);
	if (IS_ERR(chip->overheat_gpio))
		return PTR_ERR(chip->overheat_gpio);

	INIT_DELAYED_WORK(&chip->work, kc_usb_therm_work);
	platform_set_drvdata(pdev, chip);
	schedule_delayed_work(&chip->work, 0);

	return 0;
}

static int kc_usb_therm_remove(struct platform_device *pdev)
{
	struct kc_usb_therm *chip = platform_get_drvdata(pdev);

	cancel_delayed_work_sync(&chip->work);
	kc_usb_therm_apply(chip, false);

	return 0;
}

static int __maybe_unused kc_usb_therm_suspend(struct device *dev)
{
	struct kc_usb_therm *chip = dev_get_drvdata(dev);

	cancel_delayed_work_sync(&chip->work);

	return 0;
}

static int __maybe_unused kc_usb_therm_resume(struct device *dev)
{
	struct kc_usb_therm *chip = dev_get_drvdata(dev);

	schedule_delayed_work(&chip->work, msecs_to_jiffies(RESUME_POLL_MS));

	return 0;
}

static SIMPLE_DEV_PM_OPS(kc_usb_therm_pm_ops, kc_usb_therm_suspend,
			 kc_usb_therm_resume);

static const struct of_device_id kc_usb_therm_of_match[] = {
	{ .compatible = "kyocera,usb-therm" },
	{ }
};
MODULE_DEVICE_TABLE(of, kc_usb_therm_of_match);

static struct platform_driver kc_usb_therm_driver = {
	.driver = {
		.name = "kyocera-usb-therm",
		.of_match_table = kc_usb_therm_of_match,
		.pm = &kc_usb_therm_pm_ops,
	},
	.probe = kc_usb_therm_probe,
	.remove = kc_usb_therm_remove,
};
module_platform_driver(kc_usb_therm_driver);

MODULE_DESCRIPTION("KYOCERA USB connector overheat protection");
MODULE_LICENSE("GPL v2");
