// SPDX-License-Identifier: GPL-2.0+
// (C) 2026 Celliwig <celliwig@nym.hush.com>
//
// Rewrite of Realtek RNG driver 'rtd-rng.c' (Cy Huang - 2015-2016 Realtek)
//

//#include <clk.h>
#include <dm.h>
#include <rng.h>
#include <asm/io.h>
#include <linux/delay.h>
#include <rtk/rtk_chip.h>


/* RTD129X */
#define RTD129X_RNG_REG_CALI_CHK			0x18
#define RTD129X_RNG_REG_ANA				0x14
#define RTD129X_RNG_REG_CALI_RETURN			0x20
#define RTD129X_RNG_REG_LOCK_CHK			0x24
#define RTD129X_RNG_REG_RETURN3				0x2c
#define RTD129X_RNG_REG_RETURN4				0x30
#define RTD129X_RNG_REG_RESULTR				0x38
#define RTD129X_RNG_REG_DUMMY				0x44

/* RTD139X */
#define RTD139X_RNG_REG_CTRL				0x00
#define RTD139X_RNG_REG_CALI_CHK			0x08
#define RTD139X_RNG_REG_ANA				0x04
#define RTD139X_RNG_REG_CALI_RETURN			0x10
#define RTD139X_RNG_REG_LOCK_CHK			0x14
#define RTD139X_RNG_REG_RETURN3				0x1c
#define RTD139X_RNG_REG_RETURN4				0x20
#define RTD139X_RNG_REG_RESULTR				0x28
#define RTD139X_RNG_REG_DUMMY				0x34
#define RTD139X_RNG_REG_ST				0x3c

/* RTD16XX */
#define RTD16XX_RNG_REG_CTRL				0x00
#define RTD16XX_RNG_REG_CALI_CHK			0x08
#define RTD16XX_RNG_REG_ANALOG				0x04
#define RTD16XX_RNG_REG_CALI_CTRL			0x0c
#define RTD16XX_RNG_REG_CALI_RETURN0			0x10
#define RTD16XX_RNG_REG_LOCK_CHK			0x14
#define RTD16XX_RNG_REG_RETURN0				0x1c
#define RTD16XX_RNG_REG_RETURN1				0x20
#define RTD16XX_RNG_REG_RETURN2				0x24
#define RTD16XX_RNG_REG_RESULTR				0x28
#define RTD16XX_RNG_REG_DUMMY				0x34
#define RTD16XX_RNG_REG_ST				0x3c
/* RTD16xx changes this RNG_RETURN3 as 0 */
#define RTD16XX_RNG_REG_RETURN3				RTD16XX_RNG_REG_RETURN0


#define MAX_1MS_TO_CNT					1000
#define MAX_HW_FIFO_DEPTH				16
#define MAX_HW_FIFO_SIZE				(MAX_HW_FIFO_DEPTH * 4)
#define WORD_SZ						4

#define msleep(a)					udelay(a * 1000)


struct rtk_rng_priv {
	void __iomem		*rng_base;
	void __iomem		*rng_chk;
	void __iomem		*rng_data;
	enum rtd_chip_id	chip_id;
};


static int rtk_rng_read(struct udevice *dev, void *data, size_t len)
{
	struct rtk_rng_priv *priv = dev_get_priv(dev);
	size_t current_size = 0;
	u32 *data_ptr = data;
	size_t max_size;
	u32 rngval;
	u32 timeout_count = 0;

	debug("%s: start\n", __func__);

	/* Calculate maximum size of bytes to transfer back to caller */
	max_size = min_t(size_t, MAX_HW_FIFO_SIZE, len);

	/* Read random data from hardware */
	do {
		/* Wait for data to become available */
		while (! (readl(priv->rng_chk) & 0x1) ) {
			if (timeout_count++ > MAX_1MS_TO_CNT) {
				pr_err("%s: timeout\n", __func__);
				return -EINVAL;
			}
			udelay(1);
		}
		rngval = readl(priv->rng_data);

		*data_ptr++ = rngval;
		current_size += WORD_SZ;

		/* Ensure we stay on 32bit boundary */
		if ((max_size - current_size) < WORD_SZ)
			break;
	} while (current_size < max_size);

	return 0;
}


static int rtk_rng_enable(struct rtk_rng_priv *priv)
{

	debug("%s: enable\n", __func__);

	if (is_chip_rtk129x(priv->chip_id)) {
		debug("%s: rtk129x\n", __func__);
		writel(0xd8000220, priv->rng_base + RTD129X_RNG_REG_CALI_CHK);
		writel(0xd8000220, priv->rng_base + RTD129X_RNG_REG_LOCK_CHK);
		writel(0x00008891, priv->rng_base + RTD129X_RNG_REG_ANA);
		priv->rng_chk = priv->rng_base + RTD129X_RNG_REG_RETURN3;
		priv->rng_data = priv->rng_base + RTD129X_RNG_REG_RESULTR;
	} else if (is_chip_rtk139x(priv->chip_id)) {
		debug("%s: rtk139x\n", __func__);
		writel(0x00001000, priv->rng_base + RTD139X_RNG_REG_CTRL);
		writel(0x24a524a4, priv->rng_base + RTD139X_RNG_REG_CALI_CHK);
		writel(0x300021c0, priv->rng_base + RTD139X_RNG_REG_LOCK_CHK);
		writel(0x00008b91, priv->rng_base + RTD139X_RNG_REG_ANA);
		writel(0x00014062, priv->rng_base + RTD139X_RNG_REG_ST);
		priv->rng_chk = priv->rng_base + RTD139X_RNG_REG_RETURN3;
		priv->rng_data = priv->rng_base + RTD139X_RNG_REG_RESULTR;
	} else if (is_chip_rtk16xx(priv->chip_id)) {
		debug("%s: rtk16xx\n", __func__);
		writel(0x00008000, priv->rng_base + RTD16XX_RNG_REG_CTRL);
		writel(0x010c1041, priv->rng_base + RTD16XX_RNG_REG_CALI_CTRL);
		writel(0x24a524a4, priv->rng_base + RTD16XX_RNG_REG_CALI_CHK);
		writel(0x300021c0, priv->rng_base + RTD16XX_RNG_REG_LOCK_CHK);
		writel(0x00008b91, priv->rng_base + RTD16XX_RNG_REG_ANALOG);
		priv->rng_chk = priv->rng_base + RTD16XX_RNG_REG_RETURN3;
		priv->rng_data = priv->rng_base + RTD16XX_RNG_REG_RESULTR;
	} else {
		pr_err("%s: unknown chipset\n", __func__);
		return -EINVAL;
	}

	/* Wait for RNG to become active */
	msleep(2);

	return 0;
}


static int rtk_rng_probe(struct udevice *dev)
{
	struct rtk_rng_priv *priv = dev_get_priv(dev);

	debug("%s: start\n", __func__);

	/* Get chip ID */
	priv->chip_id = get_rtk_chip_id();

	/* Get address */
	priv->rng_base = dev_remap_addr_index(dev, 0);
	if (priv->rng_base == NULL) {
		pr_err("%s: failed to find RNG address\n", __func__);
		return -ENODEV;
	}
	debug("%s: RNG base = 0x%llx\n", __func__, (u64) priv->rng_base);

	rtk_rng_enable(priv);

	return 0;
}


static const struct dm_rng_ops rtk_rng_ops = {
	.read = rtk_rng_read,
};


static const struct udevice_id rtk_rng_of_match[] = {
	{ .compatible = "Realtek,rtk-rng", },
	{},
};


U_BOOT_DRIVER(rtk_rng) = {
	.name		= "rtk-rng",
	.id		= UCLASS_RNG,
	.of_match	= rtk_rng_of_match,
	.ops		= &rtk_rng_ops,
	.probe		= rtk_rng_probe,
	.priv_auto	= sizeof(struct rtk_rng_priv),
};
