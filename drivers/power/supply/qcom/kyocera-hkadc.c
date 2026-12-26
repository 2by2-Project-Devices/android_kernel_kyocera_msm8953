// SPDX-License-Identifier: GPL-2.0
/*
 * Temperature of the camera for the KYOCERA camera HAL
 *
 * The HAL stops the camera when it gets too hot. It reads the temperature
 * in degrees Celsius from /sys/class/power_supply/hkadc/camera_therm.
 */

#include <linux/device.h>
#include <linux/err.h>
#include <linux/iio/consumer.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/power_supply.h>

struct kyocera_hkadc {
	struct iio_channel *therm;
	struct power_supply *psy;
};

static ssize_t camera_therm_show(struct device *dev,
				 struct device_attribute *attr, char *buf)
{
	struct power_supply *psy = dev_get_drvdata(dev);
	struct kyocera_hkadc *hkadc = power_supply_get_drvdata(psy);
	int rc, temp;

	/* The ADC reports millidegrees */
	rc = iio_read_channel_processed(hkadc->therm, &temp);
	if (rc < 0)
		return rc;

	return scnprintf(buf, PAGE_SIZE, "%d\n", temp / 1000);
}
static DEVICE_ATTR_RO(camera_therm);

/* The core calls this for every power supply, even without properties */
static int kyocera_hkadc_get_property(struct power_supply *psy,
				      enum power_supply_property psp,
				      union power_supply_propval *val)
{
	return -EINVAL;
}

static const struct power_supply_desc kyocera_hkadc_desc = {
	.name = "hkadc",
	.type = POWER_SUPPLY_TYPE_UNKNOWN,
	.get_property = kyocera_hkadc_get_property,
};

static int kyocera_hkadc_probe(struct platform_device *pdev)
{
	struct power_supply_config cfg = {};
	struct kyocera_hkadc *hkadc;
	int rc;

	hkadc = devm_kzalloc(&pdev->dev, sizeof(*hkadc), GFP_KERNEL);
	if (!hkadc)
		return -ENOMEM;

	hkadc->therm = devm_iio_channel_get(&pdev->dev, "camera_therm");
	if (IS_ERR(hkadc->therm))
		return PTR_ERR(hkadc->therm);

	cfg.drv_data = hkadc;
	cfg.of_node = pdev->dev.of_node;
	hkadc->psy = power_supply_register(&pdev->dev, &kyocera_hkadc_desc,
					   &cfg);
	if (IS_ERR(hkadc->psy))
		return PTR_ERR(hkadc->psy);

	rc = device_create_file(&hkadc->psy->dev, &dev_attr_camera_therm);
	if (rc) {
		power_supply_unregister(hkadc->psy);
		return rc;
	}

	platform_set_drvdata(pdev, hkadc);

	return 0;
}

static int kyocera_hkadc_remove(struct platform_device *pdev)
{
	struct kyocera_hkadc *hkadc = platform_get_drvdata(pdev);

	device_remove_file(&hkadc->psy->dev, &dev_attr_camera_therm);
	power_supply_unregister(hkadc->psy);

	return 0;
}

static const struct of_device_id kyocera_hkadc_of_match[] = {
	{ .compatible = "kyocera,hkadc" },
	{ }
};
MODULE_DEVICE_TABLE(of, kyocera_hkadc_of_match);

static struct platform_driver kyocera_hkadc_driver = {
	.driver = {
		.name = "kyocera-hkadc",
		.of_match_table = kyocera_hkadc_of_match,
	},
	.probe = kyocera_hkadc_probe,
	.remove = kyocera_hkadc_remove,
};
module_platform_driver(kyocera_hkadc_driver);

MODULE_DESCRIPTION("KYOCERA camera temperature");
MODULE_LICENSE("GPL v2");
