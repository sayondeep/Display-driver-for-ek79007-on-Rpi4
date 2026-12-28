// SPDX-License-Identifier: GPL-2.0
/*
 * DSI panel driver for the 7-inch 1024x600 display of the
 * ESP32-P4-Function-EV-Board (EK79007 driver chip).
 *
 * Tells Linux which video mode the panel needs (step 7 of
 * docs/development-steps.md) and switches the panel on and off (step 8).
 *
 * The start-up commands are the ones Espressif's ESP-IDF driver
 * (esp_lcd_ek79007) sends to this same display.
 *
 * Written for the 6.8 kernel API.
 */
#include <linux/backlight.h>
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/io.h>
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>

#include <video/mipi_display.h>

#include <drm/drm_mipi_dsi.h>
#include <drm/drm_modes.h>
#include <drm/drm_panel.h>
#include <drm/drm_probe_helper.h>

/* EK79007 registers, from its datasheet. */
#define EK79007_GAMMA1		0x80	/* 0x80 to 0x86: colour curve */
#define EK79007_GAMMA2		0x81
#define EK79007_GAMMA3		0x82
#define EK79007_GAMMA4		0x83
#define EK79007_GAMMA5		0x84
#define EK79007_GAMMA6		0x85
#define EK79007_GAMMA7		0x86
#define EK79007_TEST_CTRL	0xb1
#define EK79007_BIST		0x08	/* bit 3; show the built-in test pictures */
#define EK79007_PANEL_CTRL	0xb2
#define EK79007_2_LANES		0x10	/* bit 4; the default, 0, is 4 lanes */

/*
 * Registers of the Pi 4's DSI block, from the kernel's vc4_dsi.c. See
 * ek79007_enable() for why a panel driver touches them.
 */
#define PI_DSI_DISP0_CTRL	0x28
#define PI_DSI_DISP0_ENABLE	BIT(0)	/* send the video */
#define PI_DSI_DISP0_FILL_HBP	BIT(7)	/* gap before the picture in a line */
#define PI_DSI_DISP0_FILL_HFP	BIT(8)	/* gap after the picture in a line */
#define PI_DSI_DISP0_FILL_VBLP	BIT(9)	/* the empty lines between frames */
#define PI_DSI_DISP0_FILL_ALL	(PI_DSI_DISP0_FILL_HBP | \
				 PI_DSI_DISP0_FILL_HFP | \
				 PI_DSI_DISP0_FILL_VBLP)
#define PI_DSI_STAT		0x38
#define PI_DSI_STAT_LANE0_IDLE	BIT(24)	/* write 1 to clear */

/*
 * For fault-finding. When set, the panel draws its own test pictures and
 * ignores the video from the Pi. Read each time the panel is switched on.
 */
static bool bist;
module_param(bist, bool, 0644);
MODULE_PARM_DESC(bist, "Show the panel's built-in test pictures (default: off)");

static bool drive_when_off = true;
module_param(drive_when_off, bool, 0644);
MODULE_PARM_DESC(drive_when_off,
		 "Let the panel drive itself, unseen, while the screen is off (default: on)");

/* Everything the driver remembers about one panel. */
struct ek79007 {
	struct drm_panel panel;
	struct mipi_dsi_device *dsi;
	struct gpio_desc *reset;
	void __iomem *pi_dsi;	/* the Pi 4's DSI registers, or NULL */
	bool self_driven;	/* showing its own pictures while off */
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

/*
 * Reset pulse, with the delays from the datasheet's power-on sequence.
 * 1 means "in reset" and 0 means "running": the overlay marks the pin as
 * active low, so the kernel turns 1 into 0 V.
 */
static void ek79007_reset(struct ek79007 *ctx)
{
	gpiod_set_value_cansleep(ctx->reset, 0);
	msleep(20);
	gpiod_set_value_cansleep(ctx->reset, 1);
	msleep(30);
	gpiod_set_value_cansleep(ctx->reset, 0);
	msleep(55);
}

/* mipi_dsi_dcs_write_seq() returns from this function if a command fails. */
static int ek79007_send_init(struct ek79007 *ctx)
{
	struct mipi_dsi_device *dsi = ctx->dsi;

	/* The panel starts in 4-lane mode; only 2 lanes are connected. */
	mipi_dsi_dcs_write_seq(dsi, EK79007_PANEL_CTRL, EK79007_2_LANES);

	mipi_dsi_dcs_write_seq(dsi, EK79007_GAMMA1, 0x8b);
	mipi_dsi_dcs_write_seq(dsi, EK79007_GAMMA2, 0x78);
	mipi_dsi_dcs_write_seq(dsi, EK79007_GAMMA3, 0x84);
	mipi_dsi_dcs_write_seq(dsi, EK79007_GAMMA4, 0x88);
	mipi_dsi_dcs_write_seq(dsi, EK79007_GAMMA5, 0xa8);
	mipi_dsi_dcs_write_seq(dsi, EK79007_GAMMA6, 0xe3);
	mipi_dsi_dcs_write_seq(dsi, EK79007_GAMMA7, 0x88);

	if (bist)
		mipi_dsi_dcs_write_seq(dsi, EK79007_TEST_CTRL, EK79007_BIST);

	return 0;
}

/*
 * Set the panel up, but leave it asleep: it may only be awake for 30 ms without
 * a picture, so ek79007_enable() wakes it. Called before the Pi starts sending
 * the picture.
 */
static int ek79007_prepare(struct drm_panel *panel)
{
	struct ek79007 *ctx = container_of(panel, struct ek79007, panel);
	int ret;

	ek79007_reset(ctx);

	ret = ek79007_send_init(ctx);
	if (ret) {
		dev_err(panel->dev, "start-up commands failed: %d\n", ret);
		gpiod_set_value_cansleep(ctx->reset, 1);
		return ret;
	}

	dev_info(panel->dev, "panel on%s\n", bist ? ", test pictures" : "");
	return 0;
}

/*
 * Stop the video while data lane 0 rests between two lines, so that no packet
 * is cut in half. A line takes 26 us; it gives up after about 100 us.
 *
 * The gaps must not be filled for this. Otherwise there is no rest to wait for,
 * and the Pi can go on sending filler, so that no command gets through.
 */
static void ek79007_pause_video(struct ek79007 *ctx)
{
	void __iomem *stat = ctx->pi_dsi + PI_DSI_STAT;
	void __iomem *disp0 = ctx->pi_dsi + PI_DSI_DISP0_CTRL;
	unsigned long flags;
	u32 val;
	int i;

	/*
	 * Have ordinary video running for at least a frame (17 ms). Straight after
	 * power-on there may be no lines to wait for yet.
	 */
	val = readl(disp0) & ~PI_DSI_DISP0_FILL_ALL;
	writel(val | PI_DSI_DISP0_ENABLE, disp0);
	msleep(20);

	local_irq_save(flags);
	/* First see the lane busy, then idle: that is the start of a gap. */
	for (i = 0; i < 500; i++) {
		writel(PI_DSI_STAT_LANE0_IDLE, stat);
		if (!(readl(stat) & PI_DSI_STAT_LANE0_IDLE))
			break;
		ndelay(100);
	}
	for (i = 0; i < 500; i++) {
		if (readl(stat) & PI_DSI_STAT_LANE0_IDLE)
			break;
		ndelay(100);
	}
	writel(val & ~PI_DSI_DISP0_ENABLE, disp0);
	local_irq_restore(flags);

	usleep_range(1500, 2000);
}

/*
 * Start the video in a way this panel accepts.
 *
 * Between lines the Pi lets the data lanes rest (LP-11) and wakes them for the
 * next packet. The EK79007 rejects every wake-up that begins with a sync or
 * picture packet from the Pi's video hardware: it reports an error and stays
 * black. It accepts a wake-up that begins with a filler (blanking) packet.
 * Measured in evidence/08-first-picture/first-picture-clean-start.txt.
 *
 * So fill every gap, which keeps the lanes awake all the time, and restart
 * from inside a gap, so that the one remaining wake-up begins with filler.
 *
 * The Pi's DSI driver has no option for this, so it is done here, behind its
 * back. A clean solution would be a change to vc4_dsi.c.
 */
static void ek79007_start_video(struct ek79007 *ctx)
{
	void __iomem *disp0 = ctx->pi_dsi + PI_DSI_DISP0_CTRL;

	writel(readl(disp0) | PI_DSI_DISP0_FILL_ALL | PI_DSI_DISP0_ENABLE, disp0);
}

/*
 * Wake the panel and give it a picture. The datasheet (10.1.1) wants the video
 * within 30 ms of waking, and the backlight at least 200 ms after the video.
 */
static int ek79007_enable(struct drm_panel *panel)
{
	struct ek79007 *ctx = container_of(panel, struct ek79007, panel);
	u8 mode;
	int ret;

	if (ctx->pi_dsi) {
		ek79007_pause_video(ctx);

		/*
		 * A read makes the panel hand over, and forget, its earlier errors.
		 * Do it before waking: just after, the panel is not ready to answer.
		 */
		ret = mipi_dsi_dcs_read(ctx->dsi, MIPI_DCS_GET_POWER_MODE, &mode, 1);
		if (ret < 0)
			dev_warn(panel->dev, "panel does not answer: %d\n", ret);
	}

	ret = mipi_dsi_dcs_exit_sleep_mode(ctx->dsi);
	if (ret < 0) {
		dev_err(panel->dev, "wake command failed: %d\n", ret);
		return ret;
	}
	usleep_range(6000, 7000);	/* datasheet, R11h: at least 5 ms */

	if (ctx->pi_dsi)
		ek79007_start_video(ctx);

	/* The display system switches the backlight on when this returns. */
	msleep(200);

	dev_info(panel->dev, "video on%s\n", ctx->pi_dsi ? ", gaps filled" : "");
	return 0;
}

/*
 * Switch the panel over to its built-in picture generator, which needs no video
 * from the Pi. Called with the backlight off, so nobody sees the pictures.
 *
 * The display board holds one side of the glass (VCOM) at 3.15 V for as long as
 * it has 5 V. A panel that is asleep or in reset does not work against that, and
 * most likely the steady voltage is what makes the picture shake for a minute or
 * two after the screen comes back. Driving the glass all the time prevents it.
 * Measured in evidence/14-screen-off-and-wake.
 *
 * The panel applies a new setting at the start of the next frame, so it needs
 * some video after the command.
 */
static void ek79007_drive_itself(struct ek79007 *ctx)
{
	static const u8 on[] = { EK79007_TEST_CTRL, EK79007_BIST };
	ssize_t ret;

	ek79007_pause_video(ctx);
	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, on, sizeof(on));
	if (ret < 0)
		dev_warn(&ctx->dsi->dev, "picture generator command failed: %zd\n",
			 ret);
	ek79007_start_video(ctx);
	msleep(100);
	ek79007_pause_video(ctx);
}

/*
 * Put the panel to sleep. Called with the backlight off and the DSI link still
 * running. The datasheet wants the video to go on while the panel discharges.
 */
static int ek79007_disable(struct drm_panel *panel)
{
	struct ek79007 *ctx = container_of(panel, struct ek79007, panel);
	int ret;

	ctx->self_driven = drive_when_off && ctx->pi_dsi;
	if (ctx->self_driven) {
		ek79007_drive_itself(ctx);
		return 0;
	}

	/* With every gap filled there is no room for a command: make some. */
	if (ctx->pi_dsi)
		ek79007_pause_video(ctx);

	ret = mipi_dsi_dcs_enter_sleep_mode(ctx->dsi);
	if (ret < 0)
		dev_warn(panel->dev, "sleep command failed: %d\n", ret);

	if (ctx->pi_dsi)
		ek79007_start_video(ctx);
	msleep(300);

	/* Leave the video stopped cleanly for the Pi's DSI driver to switch off. */
	if (ctx->pi_dsi)
		ek79007_pause_video(ctx);

	return 0;
}

/* Switch the panel off. Called after the picture has stopped. */
static int ek79007_unprepare(struct drm_panel *panel)
{
	struct ek79007 *ctx = container_of(panel, struct ek79007, panel);

	/* A reset would stop the picture generator. The next prepare resets. */
	if (!ctx->self_driven)
		gpiod_set_value_cansleep(ctx->reset, 1);

	dev_info(panel->dev, "panel off%s\n",
		 ctx->self_driven ? ", driving itself" : "");
	return 0;
}

static const struct drm_panel_funcs ek79007_funcs = {
	.prepare = ek79007_prepare,
	.enable = ek79007_enable,
	.disable = ek79007_disable,
	.unprepare = ek79007_unprepare,
	.get_modes = ek79007_get_modes,
};

/* Find the DSI registers, but only on the Pi 4, where the bits are known. */
static void __iomem *ek79007_map_pi_dsi(struct mipi_dsi_device *dsi)
{
	struct device *host = dsi->host->dev;
	struct resource *res;

	if (!of_device_is_compatible(host->of_node, "brcm,bcm2711-dsi1"))
		return NULL;

	res = platform_get_resource(to_platform_device(host), IORESOURCE_MEM, 0);
	if (!res)
		return NULL;

	return devm_ioremap(&dsi->dev, res->start, resource_size(res));
}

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

	/* Claim the reset pin and hold the panel in reset until prepare. */
	ctx->reset = devm_gpiod_get(dev, "reset", GPIOD_OUT_HIGH);
	if (IS_ERR(ctx->reset))
		return dev_err_probe(dev, PTR_ERR(ctx->reset),
				     "cannot get reset GPIO\n");

	ctx->pi_dsi = ek79007_map_pi_dsi(dsi);
	if (!ctx->pi_dsi)
		dev_warn(dev, "not a Pi 4 DSI port: the panel may stay black\n");

	/*
	 * How the Pi must talk to this panel.
	 *
	 * LPM: send commands at low speed.
	 * CLOCK_NON_CONTINUOUS: let the clock lane go idle when there is nothing
	 * to send. The datasheet wants every lane idle while the panel is reset;
	 * without this flag the Pi's clock is already running by then.
	 */
	dsi->lanes = 2;
	dsi->format = MIPI_DSI_FMT_RGB888;
	dsi->mode_flags = MIPI_DSI_MODE_VIDEO | MIPI_DSI_MODE_LPM |
			  MIPI_DSI_CLOCK_NON_CONTINUOUS;

	/* Register the panel, so that the display system can find it. */
	drm_panel_init(&ctx->panel, dev, &ek79007_funcs,
		       DRM_MODE_CONNECTOR_DSI);

	/*
	 * Find the backlight named in the device tree. From then on the display
	 * system switches it on after enable and off before disable. If its driver
	 * is not loaded yet, the kernel calls probe again later.
	 *
	 * drm_panel_of_backlight() is meant for this, but it does nothing, without
	 * an error, on kernels like Ubuntu's: there the display core is built in
	 * and backlight support is a module, which built-in code cannot call.
	 */
	ctx->panel.backlight = devm_of_find_backlight(dev);
	if (IS_ERR(ctx->panel.backlight))
		return dev_err_probe(dev, PTR_ERR(ctx->panel.backlight),
				     "cannot get backlight\n");

	/* Have the DSI link up and idle before prepare sends commands. */
	ctx->panel.prepare_prev_first = true;
	drm_panel_add(&ctx->panel);

	/* Tell the Pi's DSI hardware driver that the panel is ready. */
	ret = mipi_dsi_attach(dsi);
	if (ret) {
		drm_panel_remove(&ctx->panel);
		return dev_err_probe(dev, ret, "cannot attach to DSI host\n");
	}

	dev_info(dev, "probed: 1024x600, %u lanes\n", dsi->lanes);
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
