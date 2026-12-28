// SPDX-License-Identifier: GPL-2.0
/*
 * Step 3 of docs/development-steps.md: a driver bound from the device tree.
 *
 * The overlay in p4-gpio-demo-overlay.dts (this folder) declares a device with
 * the compatible string "p4-display,gpio-demo" and a "demo-gpios" property.
 * The kernel matches that device to this driver and calls probe, which
 * claims the pin and drives it high. Removing the driver drives it low
 * and releases it.
 *
 * Written for the 6.8 kernel API (remove_new).
 */
#include <linux/gpio/consumer.h>
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/platform_device.h>

static int p4_gpio_demo_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct gpio_desc *demo;

	/*
	 * Look up "demo-gpios" in this device's node and claim the pin as an
	 * output, initially high. "devm" means the kernel releases it for us
	 * when the driver is removed or if probe fails later.
	 */
	demo = devm_gpiod_get(dev, "demo", GPIOD_OUT_HIGH);
	if (IS_ERR(demo))
		return dev_err_probe(dev, PTR_ERR(demo),
				     "cannot get demo GPIO\n");

	gpiod_set_consumer_name(demo, "p4-gpio-demo");

	/* Keep the pin handle so remove can find it again. */
	platform_set_drvdata(pdev, demo);

	dev_info(dev, "probed: demo pin driven high\n");
	return 0;
}

static void p4_gpio_demo_remove(struct platform_device *pdev)
{
	struct gpio_desc *demo = platform_get_drvdata(pdev);

	gpiod_set_value_cansleep(demo, 0);
	dev_info(&pdev->dev, "removed: demo pin driven low and released\n");
}

/* The device tree "compatible" strings this driver handles. */
static const struct of_device_id p4_gpio_demo_of_match[] = {
	{ .compatible = "p4-display,gpio-demo" },
	{ }
};
MODULE_DEVICE_TABLE(of, p4_gpio_demo_of_match);

static struct platform_driver p4_gpio_demo_driver = {
	.probe = p4_gpio_demo_probe,
	.remove_new = p4_gpio_demo_remove,
	.driver = {
		.name = "p4-gpio-demo",
		.of_match_table = p4_gpio_demo_of_match,
	},
};
module_platform_driver(p4_gpio_demo_driver);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Device-tree-bound GPIO demo driver");
