// SPDX-License-Identifier: GPL-2.0
/*
 * DSI panel driver for the 7-inch 1024x600 display of the
 * ESP32-P4-Function-EV-Board (EK79007 driver chip).
 *
 * Step 7 of docs/development-steps.md: the skeleton. It tells Linux that a
 * panel exists and which video mode it needs. It does not reset the panel or
 * send it any commands yet, so the screen stays black. Step 8 adds that.
 *
 * Written for the 6.8 kernel API.
 */
#include <linux/mod_devicetable.h>
#include <linux/module.h>

#include <drm/drm_mipi_dsi.h>
#include <drm/drm_modes.h>
#include <drm/drm_panel.h>
#include <drm/drm_probe_helper.h>

/* Everything the driver remembers about one panel. */
struct ek79007 {
	struct drm_panel panel;
	struct mipi_dsi_device *dsi;
};

/*
 * The video mode, chosen to stay inside the EK79007's 2-lane limits.
 *
 * Link speed per lane = pixel clock * 24 bits / 2 lanes
 *                     = 50 MHz * 12 = 600 Mbps (the panel's limit is 650).
 * The Pi 4 can produce exactly 600: its 3 GHz clock divided by 5.
 *
 * Refresh rate = 50 MHz / (1312 * 635) = 60 Hz.
 */
static const struct drm_display_mode ek79007_mode = {
	.clock = 50000,				/* kHz */

	.hdisplay = 1024,			/* visible pixels */
	.hsync_start = 1024 + 128,		/* + front porch */
	.hsync_end = 1024 + 128 + 10,		/* + sync pulse */
	.htotal = 1024 + 128 + 10 + 150,	/* + back porch = 1312 */

	.vdisplay = 600,			/* visible lines */
	.vsync_start = 600 + 12,		/* + front porch */
	.vsync_end = 600 + 12 + 1,		/* + sync pulse */
	.vtotal = 600 + 12 + 1 + 22,		/* + back porch = 635 */

	.width_mm = 154,
	.height_mm = 86,
	.type = DRM_MODE_TYPE_DRIVER | DRM_MODE_TYPE_PREFERRED,
};

/* The display system asks: which modes does this panel support? */
static int ek79007_get_modes(struct drm_panel *panel,
			     struct drm_connector *connector)
{
	return drm_connector_helper_get_modes_fixed(connector, &ek79007_mode);
}

/* Step 8 adds .prepare (switch the panel on) and .unprepare (off). */
static const struct drm_panel_funcs ek79007_funcs = {
	.get_modes = ek79007_get_modes,
};

static int ek79007_probe(struct mipi_dsi_device *dsi)
{
	struct device *dev = &dsi->dev;
	struct ek79007 *ctx;
	int ret;

	ctx = devm_kzalloc(dev, sizeof(*ctx), GFP_KERNEL);
	if (!ctx)
		return -ENOMEM;

	ctx->dsi = dsi;
	mipi_dsi_set_drvdata(dsi, ctx);

	/* How the Pi must talk to this panel. */
	dsi->lanes = 2;
	dsi->format = MIPI_DSI_FMT_RGB888;
	dsi->mode_flags = MIPI_DSI_MODE_VIDEO;

	/* Register the panel, so that the display system can find it. */
	drm_panel_init(&ctx->panel, dev, &ek79007_funcs,
		       DRM_MODE_CONNECTOR_DSI);
	drm_panel_add(&ctx->panel);

	/* Tell the Pi's DSI hardware driver that the panel is ready. */
	ret = mipi_dsi_attach(dsi);
	if (ret) {
		drm_panel_remove(&ctx->panel);
		return dev_err_probe(dev, ret, "cannot attach to DSI host\n");
	}

	dev_info(dev, "probed: 1024x600, %u lanes (skeleton, screen stays black)\n",
		 dsi->lanes);
	return 0;
}

static void ek79007_remove(struct mipi_dsi_device *dsi)
{
	struct ek79007 *ctx = mipi_dsi_get_drvdata(dsi);

	/* The reverse of probe, in the reverse order. */
	mipi_dsi_detach(dsi);
	drm_panel_remove(&ctx->panel);
}

static const struct of_device_id ek79007_of_match[] = {
	{ .compatible = "p4-display,ek79007" },
	{ }
};
MODULE_DEVICE_TABLE(of, ek79007_of_match);

static struct mipi_dsi_driver ek79007_driver = {
	.probe = ek79007_probe,
	.remove = ek79007_remove,
	.driver = {
		.name = "panel-ek79007",
		.of_match_table = ek79007_of_match,
	},
};
module_mipi_dsi_driver(ek79007_driver);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("EK79007 1024x600 MIPI DSI panel driver");
