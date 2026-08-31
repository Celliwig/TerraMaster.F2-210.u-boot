// SPDX-License-Identifier: GPL-2.0+
// (C) 2026 Celliwig <celliwig@nym.hush.com>
//
// Based on max6370 driver (Pali Rohár <pali@kernel.org>)

#include <asm/io.h>
#include <dm.h>
#include <sysreset.h>
#include <linux/delay.h>
#include <wdt.h>

/* Register definitions */
#define RTK_WDT_REG_CTL			0x00
#define RTK_WDT_REG_CNTR_RST		0x04
#define RTK_WDT_REG_NMI			0x08
#define RTK_WDT_REG_OVERFLOW		0x0C
#define RTK_WDT_REG_RSTB_CNT		0x40
#define RTK_WDT_REG_WDT_OE		0x44
#define RTK_WDT_REG_REASON		-0x40

#define RTK_WDT_CMD_RESET		0x01
#define RTK_WDT_CMD_START		0xFF
#define RTK_WDT_CMD_STOP		0xA5

#define RTK_WDT_SYS_CLK			27000

struct rtk_wdt {
	void __iomem	*reg;
};

/* WDT: start count down */
static int rtk_wdt_start(struct udevice *dev, u64 time_ms, ulong flags)
{
	struct rtk_wdt *wdt = dev_get_priv(dev);

	writel(RTK_WDT_CMD_STOP, wdt->reg + RTK_WDT_REG_CTL);
	writel(RTK_WDT_CMD_RESET, wdt->reg + RTK_WDT_REG_CNTR_RST);
	writel((time_ms * RTK_WDT_SYS_CLK), wdt->reg + RTK_WDT_REG_OVERFLOW);
	writel(RTK_WDT_CMD_START, wdt->reg + RTK_WDT_REG_CTL);

	return 0;
}

/* WDT: stop count down */
static int rtk_wdt_stop(struct udevice *dev)
{
	struct rtk_wdt *wdt = dev_get_priv(dev);

	writel(RTK_WDT_CMD_STOP, wdt->reg + RTK_WDT_REG_CTL);

	return 0;
}

/* WDT: reset counter to initial value */
static int rtk_wdt_reset(struct udevice *dev)
{
	struct rtk_wdt *wdt = dev_get_priv(dev);

	writel(RTK_WDT_CMD_RESET, wdt->reg + RTK_WDT_REG_CNTR_RST);

	return 0;
}

/* WDT: cause watchdog to fire */
static int rtk_wdt_expire_now(struct udevice *dev, ulong flags)
{
	struct rtk_wdt *wdt = dev_get_priv(dev);

	if (flags == SYSRESET_POWER_OFF) {
		/* Update WDT OE */
		writel(0x1, wdt->reg + RTK_WDT_REG_WDT_OE);
	} else {
		/* Update WDT OE */
		writel(0x0, wdt->reg + RTK_WDT_REG_WDT_OE);
	}

	writel(RTK_WDT_CMD_STOP, wdt->reg + RTK_WDT_REG_CTL);
	writel(RTK_WDT_CMD_RESET, wdt->reg + RTK_WDT_REG_CNTR_RST);
	writel(0x01, wdt->reg + RTK_WDT_REG_OVERFLOW);
	writel(RTK_WDT_CMD_START, wdt->reg + RTK_WDT_REG_CTL);

	return 0;
}

static int rtk_wdt_probe(struct udevice *dev)
{
	struct rtk_wdt *wdt = dev_get_priv(dev);

	wdt->reg = dev_read_addr_ptr(dev);
	if (!wdt->reg)
		return -EINVAL;

	/* Update reboot reason */
	writel(0xAABBCC00, wdt->reg + RTK_WDT_REG_REASON);

	return 0;
}

static const struct wdt_ops rtk_wdt_ops = {
	.start		= rtk_wdt_start,
	.stop		= rtk_wdt_stop,
	.reset		= rtk_wdt_reset,
	.expire_now	= rtk_wdt_expire_now,
};

static const struct udevice_id rtk_wdt_ids[] = {
	{ .compatible = "realtek,rtk-watchdog" },
	{}
};

U_BOOT_DRIVER(rtk_wdt) = {
	.name = "rtk_wdt",
	.id = UCLASS_WDT,
	.of_match = rtk_wdt_ids,
	.probe = rtk_wdt_probe,
	.priv_auto = sizeof(struct rtk_wdt),
	.ops = &rtk_wdt_ops,
};
