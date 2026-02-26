// SPDX-License-Identifier: GPL-2.0+
// (C) 2026 Celliwig <celliwig@nym.hush.com>
//
// Rewrite of Realtek RTC driver 'rtc-rtk.c' (2017 Realtek Semiconductor Corp.)
//


#include <asm/io.h>
#include <clk-uclass.h>
#include <dm.h>
#include <rtc.h>


/* Registers */
#define RTK_RTC_REG_SEC			0x00
#define RTK_RTC_REG_MIN			0x04
#define RTK_RTC_REG_HR			0x08
#define RTK_RTC_REG_DAYS_LOW		0x0C
#define RTK_RTC_REG_DAYS_HIGH		0x10
#define RTK_RTC_REG_ALARM_MIN		0x14
#define RTK_RTC_REG_ALARM_HR		0x18
#define RTK_RTC_REG_ALARM_DATE_LOW	0x1C
#define RTK_RTC_REG_ALARM_DATE_HIGH	0x20
#define RTK_RTC_REG_STOP		0x24
#define RTK_RTC_REG_ACR			0x28
#define RTK_RTC_REG_EN			0x2C
#define RTK_RTC_REG_CR			0x30

#define RTK_RTC_REG_DAYS_OVERFLOW	16383


struct rtk_rtc_priv {
	struct udevice		*dev;
	void __iomem		*rtc_base;
	long			base_year;
};


static void rtk_rtc_print_registers(struct rtk_rtc_priv *priv) {
	unsigned int sec;
	unsigned int min;
	unsigned int hr;
	unsigned int days_low;
	unsigned int days_high;

	sec = readl(priv->rtc_base + RTK_RTC_REG_SEC);
	min = readl(priv->rtc_base + RTK_RTC_REG_MIN);
	hr = readl(priv->rtc_base + RTK_RTC_REG_HR);
	days_low = readl(priv->rtc_base + RTK_RTC_REG_DAYS_LOW);
	days_high = readl(priv->rtc_base + RTK_RTC_REG_DAYS_HIGH);

	printf("%s: seconds = 0x%x\n", __func__, sec);
	printf("%s: minutes = 0x%x\n", __func__, min);
	printf("%s: hours = 0x%x\n", __func__, hr);
	printf("%s: days low = 0x%x\n", __func__, days_low);
	printf("%s: days high = 0x%x\n", __func__, days_high);
}


static int rtk_rtc_enable(struct rtk_rtc_priv *priv, int en)
{
	if (priv->rtc_base == NULL)
		goto rtk_rtc_enable_err;

	if (!en) {
		debug("%s: RTC disable\n", __func__);
		writel(0x00, priv->rtc_base + RTK_RTC_REG_EN);
	} else if ((readl(priv->rtc_base + RTK_RTC_REG_EN) & 0xff) != 0x5A) {
		debug("%s: RTC enable\n", __func__);
		writel(0x5A, priv->rtc_base + RTK_RTC_REG_EN);
	} else {
		debug("%s: RTC already enabled\n", __func__);
	}

	//rtk_rtc_print_registers(priv);

	return 0;
rtk_rtc_enable_err:
	return -1;
}


static void rtk_rtc_check_rtcacr(struct rtk_rtc_priv *priv)
{
	unsigned int regval;
	unsigned int seconds;
	unsigned int minutes;
	unsigned int hours;
	unsigned int days_low;
	unsigned int days_high;

	regval = readl(priv->rtc_base + RTK_RTC_REG_ACR);
	debug("%s: RTC ACR = 0x%x\n", __func__, regval);

	if ((regval & 0x80) == 0x80)
		return;

	debug("%s: RTC set ACR\n", __func__);
	writel(0x80, priv->rtc_base + RTK_RTC_REG_ACR);

	/* Set default: 0 , 0 , 0 , 0 */
	writel(0x40, priv->rtc_base + RTK_RTC_REG_CR);
	writel(0x0, priv->rtc_base + RTK_RTC_REG_CR);
	writel(0, priv->rtc_base + RTK_RTC_REG_MIN);
	writel(0, priv->rtc_base + RTK_RTC_REG_HR);
	writel(0, priv->rtc_base + RTK_RTC_REG_DAYS_LOW);
	writel(0, priv->rtc_base + RTK_RTC_REG_DAYS_HIGH);

	seconds = readl(priv->rtc_base + RTK_RTC_REG_SEC);
	minutes = readl(priv->rtc_base + RTK_RTC_REG_MIN);
	hours = readl(priv->rtc_base + RTK_RTC_REG_HR);
	days_low = readl(priv->rtc_base + RTK_RTC_REG_DAYS_LOW);
	days_high = readl(priv->rtc_base + RTK_RTC_REG_DAYS_HIGH);

	debug("%s: RTC ACR 2 seconds = 0x%x\n", seconds);
	debug("%s: RTC ACR 2 minutes = 0x%x\n", minutes);
	debug("%s: RTC ACR 2 hours = 0x%x\n", hours);
	debug("%s: RTC ACR 2 days low = 0x%x\n", days_low);
	debug("%s: RTC ACR 2 days high = 0x%x\n", days_high);
}


static int rtk_rtc_get(struct udevice *dev, struct rtc_time *rtc_time)
{
	struct rtk_rtc_priv *priv = dev_get_priv(dev);
	struct rtc_time rtc_tmp;
	unsigned int retried = 0;
	unsigned int days, hours, minutes, seconds;
	unsigned long cur_time = 0;

rtk_rtc_get_retry:
	seconds = readl(priv->rtc_base + RTK_RTC_REG_SEC) >> 1;		// One unit represents half second
	minutes = readl(priv->rtc_base + RTK_RTC_REG_MIN);
	hours = readl(priv->rtc_base + RTK_RTC_REG_HR);
	days = readl(priv->rtc_base + RTK_RTC_REG_DAYS_LOW);
	days += readl(priv->rtc_base + RTK_RTC_REG_DAYS_HIGH) << 8;
	debug("%s: sec=0x%x, min=0x%x, day=0x%x\n", __func__, seconds, minutes, days);

	if (seconds == 0 && !retried) {
		retried++;
		goto rtk_rtc_get_retry;
	}

	/* Calculate base year offset */
        rtc_tmp.tm_year = priv->base_year;
        rtc_tmp.tm_mon = 1;
        rtc_tmp.tm_mday = 1;
        rtc_tmp.tm_hour = 0;
        rtc_tmp.tm_min = 0;
        rtc_tmp.tm_sec = 0;

	/* Calculate current time */
	cur_time = (days * 24) + hours;					// Current time in: hours
	cur_time = (cur_time * 60) + minutes;				// Current time in: minutes
	cur_time = (cur_time * 60) + seconds;				// Current time in: seconds
	cur_time += rtc_mktime(&rtc_tmp);				// Add base year offset
	rtc_to_tm(cur_time, rtc_time);
	rtc_time->tm_isdst = false;

	return 0;
}

static int rtk_rtc_set(struct udevice *dev, const struct rtc_time *new_time)
{
	struct rtk_rtc_priv *priv = dev_get_priv(dev);
	struct rtc_time rtc_tmp;
	unsigned long offset_seconds;
	unsigned int days, hms, hours, minutes, seconds;

	/* Check for unsupported year */
	if (new_time->tm_year < priv->base_year)
		return -EINVAL;

	/* Create base year date */
        rtc_tmp.tm_year = priv->base_year;
        rtc_tmp.tm_mon = 1;
        rtc_tmp.tm_mday = 1;
        rtc_tmp.tm_hour = 0;
        rtc_tmp.tm_min = 0;
        rtc_tmp.tm_sec = 0;

	/* Calculate time as offset in seconds from base year */
	offset_seconds = rtc_mktime(new_time) - rtc_mktime(&rtc_tmp);

	/* Calculate time components from offset */
	days = offset_seconds / (24 * 60 * 60);
	hms = offset_seconds % (24 * 60 * 60);
	hours = hms / 3600;
	minutes = (hms % 3600) / 60;
	seconds = ((hms % 3600) % 60) * 2;				// One unit represents half second 

	if (days > RTK_RTC_REG_DAYS_OVERFLOW) {
		pr_err("%s: RTC days field overflow....\n", __func__);
		return -EINVAL;
	}

	/* Disable RTC */
	rtk_rtc_enable(priv, 0);

	/* Update RTC values */
	writel(seconds, priv->rtc_base + RTK_RTC_REG_SEC);
	writel(minutes, priv->rtc_base + RTK_RTC_REG_MIN);
	writel(hours, priv->rtc_base + RTK_RTC_REG_HR);
	writel((days & 0xFF), priv->rtc_base + RTK_RTC_REG_DAYS_LOW);
	writel(((days >> 8) & 0x7F), priv->rtc_base + RTK_RTC_REG_DAYS_HIGH);

	/* Enable RTC */
	rtk_rtc_enable(priv, 1);

	return 0;
}


static int rtk_rtc_probe(struct udevice *dev)
{
	struct rtk_rtc_priv *priv = dev_get_priv(dev);
	struct clk_bulk clk_bulk;
	int ret;

	debug("%s: start\n", __func__);

	/* Store device pointer */
	priv->dev = dev;

	/* Get clocks & enable */
	ret = clk_get_bulk(dev, &clk_bulk);
	if (ret) {
		pr_err("%s: failed to get clocks\n", __func__);
		return ret;
	}
	debug("%s: found %u clocks\n", __func__, clk_bulk.count);
	ret = clk_enable_bulk(&clk_bulk);
	if (ret) {
		pr_err("%s: failed to get clocks\n", __func__);
		return ret;
	}

	/* Get base year */
	priv->base_year = dev_read_u32_default(dev, "rtc-base-year", 1900);

	debug("%s: base_year = %ld\n", __func__, priv->base_year);

	/* Get addresses */
	priv->rtc_base = dev_remap_addr_index(dev, 0);
	if (priv->rtc_base == NULL) {
		pr_err("%s: failed to find RTC address\n", __func__);
		return -ENODEV;
	}
	debug("%s: RTC base = 0x%llx\n", __func__, (u64) priv->rtc_base);

	rtk_rtc_check_rtcacr(priv);
	rtk_rtc_enable(priv, 1);

	return 0;
}

static const struct rtc_ops rtk_rtc_ops = {
	.get = rtk_rtc_get,
	.set = rtk_rtc_set,
};

static const struct udevice_id rtk_rtc_of_match[] = {
	{ .compatible = "realtek,rtk-rtc" },
	{},
};

U_BOOT_DRIVER(rtc_rtk) = {
	.name		= "rtc_rtk",
	.id		= UCLASS_RTC,
	.ops		= &rtk_rtc_ops,
	.probe		= rtk_rtc_probe,
	.of_match	= rtk_rtc_of_match,
	.priv_auto	= sizeof(struct rtk_rtc_priv),
};
