// SPDX-License-Identifier: GPL-2.0+
// (C) 2026 Celliwig <celliwig@nym.hush.com>
//
// Rewrite of Realtek PHY driver 'phy-rtk-sata.c' (Simon HSU <simon_hsu@realtek.com>)
//


#include <clk-uclass.h>
#include <dm.h>
#include <generic-phy.h>
#include <reset.h>
#include <asm/io.h>
#include <dm/devres.h>
#include <linux/delay.h>
#include <rtk/rtk_chip.h>


#define RTK_SATA_PHY_NUMBER		2
#define RTK_TXDRV_DEFAULT_LEVEL		3


/* Individual PHY data */
struct phy_rtk_desc {
	unsigned long		index;
	unsigned int		param_size;
	unsigned int		*param_table;
	unsigned int		txdrv_size;
	unsigned int		*txdrv_table;
	unsigned int		sprdspc_en;
	unsigned int		speed_limit;
	struct reset_ctl_bulk	*rst_bulk;
};

/* Driver data */
struct rtk_phy_priv {
	enum rtd_chip_id	chip_id;
	enum rtd_chip_revision	chip_revision;
	struct udevice		*dev;
	void __iomem		*base;
	void __iomem		*sb2base;
	unsigned int		nphys;
	struct phy_rtk_desc	**phys;
};

/* Default PHY parameters */
static const unsigned int RTK_PHY_DEFAULT_PARAMS[] = {
	0x00001111, 0x00005111, 0x00009111,
	0x336a0511, 0x336a4511, 0x336a8511,
	0xE0700111, 0xE05C4111, 0xE04A8111,
	0x00150611, 0x00154611, 0x00158611,
	0xC6000A11, 0xC6004A11, 0xC6008A11,
	0x70000211, 0x70004211, 0x70008211,
	0xC6600A11, 0xC6604A11, 0xC6608A11,
	0x20041911, 0x20045911, 0x20049911,
	0x94aa2011, 0x94aa6011, 0x94aaa011,
	0x17171511, 0x17175511, 0x17179511,
	0x07701611, 0x07705611, 0x07709611,
	0x40002a11, 0x40006a11, 0x4000aa11,
	0x29001011, 0x29005011, 0x29009011,
	0x40000C11, 0x40004C11, 0x40008C11,
	0x00271711, 0x00275711, 0x00279711,
};

/* PHY sensitivity */
static const unsigned int RTK_PHY_SENSITIVITY[][6] = {
	{ 0x72100911, 0x72104911, 0x72108911, 0x27730311, 0x27684311, 0x27688311 },
	{ 0x42100911, 0x42104911, 0x42108911, 0x276f0311, 0x276d4311, 0x276d8311 },
};

/* PHY clock delay */
static const unsigned int RTK_PHY_CLOCK_DELAY[] = {
	0x7c002a11, 0x7c006a11, 0x7c00aa11,
};

/* Enable spread-spectrum */
static const unsigned int RTK_SPRDSPC_ENABLE[] = {
	0x738E0411, 0x738E0411, 0x738E8411,
	0x35910811, 0x35914811, 0x35918811,
	0x02342711, 0x02346711, 0x0234a711,
};

/* Disable spread-spectrum */
static const unsigned int RTK_SPRDSPC_DISABLE[] = {
	0x538E0411, 0x538E4411, 0x538E8411,
};

/* Pre-configured Tx driving parameters */
static const unsigned int RTK_TXDRV_TABLE[][6] = {
	{ 0x94a52011, 0x94a56011, 0x94a5a011, 0x385a2111, 0x385a6111, 0x385aa111 },		// max_500mV
	{ 0x94a62011, 0x94a66011, 0x94a6a011, 0x486a2111, 0x486a6111, 0x486aa111 },		// max_573mV
	{ 0x94a72011, 0x94a76011, 0x94a7a011, 0x587a2111, 0x587a6111, 0x587aa111 },		// max_683mV
	{ 0x94aa2011, 0x94aa6011, 0x94aaa011, 0x88aa2111, 0x88aa6111, 0x88aaa111 },		// max_786mV
	{ 0x94aa2011, 0x94aa6011, 0x94aaa011, 0x88aa2111, 0x88aa6111, 0x88aaa111 },		// max_786mV
	{ 0x94aa2011, 0x94aa6011, 0x94aaa011, 0x88aa2111, 0x88aa6111, 0x88aaa111 },		// max_786mV
	{ 0x94aa2011, 0x94aa6011, 0x94aaa011, 0x88aa2111, 0x88aa6111, 0x88aaa111 },		// max_786mV
	{ 0x94aa2011, 0x94aa6011, 0x94aaa011, 0x88aa2111, 0x88aa6111, 0x88aaa111 },		// max_786mV
};


static void writel_delay(unsigned int value, void __iomem *address)
{
	debug("%s: %p := 0x%08x\n", __func__, address, value);
	writel(value, address);
	mdelay(1);
}


static int rtk_phy_power_on(struct phy *phy)
{
	struct rtk_phy_priv *priv = dev_get_priv(phy->dev);
	struct phy_rtk_desc *pdesc = NULL;

	debug("%s: [%lu] start\n", __func__, phy->id);

	/* Iterate through PHYs */
	for (int i = 0; i < priv->nphys; i++) {
		/* Check if this is the described PHY */
		if (phy->id == priv->phys[i]->index) {
			pdesc = priv->phys[i];
			break;
		}
	}

	/* Check that a PHY has been found */
	if (pdesc) {
		if (!IS_ERR(pdesc->rst_bulk)) {
			reset_assert_bulk(pdesc->rst_bulk);
			reset_deassert_bulk(pdesc->rst_bulk);
			debug("%s: released PHY [%lu]\n", __func__, pdesc->index);
		}
	} else {
		pr_err("%s: failed to get PHY [%lu]\n", __func__, phy->id);
		return -EINVAL;
	}

	return 0;
}


static int rtk_phy_power_off(struct phy *phy)
{
	struct rtk_phy_priv *priv = dev_get_priv(phy->dev);
	struct phy_rtk_desc *pdesc = NULL;

	debug("%s: [%lu] start\n", __func__, phy->id);

	/* Iterate through PHYs */
	for (int i = 0; i < priv->nphys; i++) {
		/* Check if this is the described PHY */
		if (phy->id == priv->phys[i]->index) {
			pdesc = priv->phys[i];
			break;
		}
	}

	/* Check that a PHY has been found */
	if (pdesc) {
		if (!IS_ERR(pdesc->rst_bulk)) {
			reset_assert_bulk(pdesc->rst_bulk);
			debug("%s: reset PHY [%lu]\n", __func__, pdesc->index);
		}
	} else {
		pr_err("%s: failed to get PHY [%lu]\n", __func__, phy->id);
		return -EINVAL;
	}

	return 0;
}


static int rtk_phy_init(struct phy *phy)
{
	struct rtk_phy_priv *priv = dev_get_priv(phy->dev);
	struct phy_rtk_desc *pdesc = NULL;
	void __iomem *base = priv->base;
	void __iomem *sb2base = priv->sb2base;
	unsigned int *prop_arr, prop_size;
	unsigned int regval;

	debug("%s: [%lu] start\n", __func__, phy->id);

	/* Iterate through PHYs */
	for (int i = 0; i < priv->nphys; i++) {
		/* Check if this is the described PHY */
		if (phy->id == priv->phys[i]->index) {
			pdesc = priv->phys[i];
			break;
		}
	}

	/* Check that a PHY has been found */
	if (pdesc) {
		regval = readl(sb2base);
		if (pdesc->index == 0) {
			regval = regval | BIT(0) | BIT(2) | BIT(4) | BIT(8);
		} else {
			regval = regval | BIT(1) | BIT(3) | BIT(5);
		}
		writel(regval, sb2base);

		writel_delay(pdesc->index, base + 4);

		/* Set PHY parameters */
		for (int i = 0; i < pdesc->param_size; i++) {
			writel_delay(pdesc->param_table[i], base);
		}

		/* Set PHY Tx driving paramters */
		for (int i = 0; i < pdesc->txdrv_size; i++) {
			writel_delay(pdesc->txdrv_table[i], base);
		}

		/* Enable/disable spread-spectrum */
		if (pdesc->sprdspc_en) {
			prop_arr = (unsigned int *) &RTK_SPRDSPC_ENABLE;
			prop_size = sizeof(RTK_SPRDSPC_ENABLE) / sizeof(unsigned int);
		} else {
			prop_arr = (unsigned int *) &RTK_SPRDSPC_DISABLE;
			prop_size = sizeof(RTK_SPRDSPC_DISABLE) / sizeof(unsigned int);
		}
		for (int i = 0; i < prop_size; i++) {
			writel_delay(prop_arr[i], base);
		}

		/* Set PHY sensitivity */
		if (is_chip_rtk129x(priv->chip_id)) {
			if ((priv->chip_revision == RTD129x_CHIP_A00) || (priv->chip_revision == RTD129x_CHIP_A01)) {
				prop_arr = (unsigned int *) RTK_PHY_SENSITIVITY[0];
			} else if (priv->chip_revision == RTD129x_CHIP_B00) {
				prop_arr = (unsigned int *) RTK_PHY_SENSITIVITY[1];
			} else {
				prop_arr = (unsigned int *) RTK_PHY_SENSITIVITY[1];
			}
			prop_size = sizeof(*RTK_PHY_SENSITIVITY) / sizeof(unsigned int);
			for (int i = 0; i < prop_size; i++) {
				writel_delay(prop_arr[i], base);
			}
		}

		/* Set PHY clock delay */
		if ((is_chip_rtk129x(priv->chip_id)) && (priv->chip_revision == RTD129x_CHIP_B00)) {
			prop_arr = (unsigned int *) &RTK_PHY_CLOCK_DELAY;
			prop_size = sizeof(RTK_PHY_CLOCK_DELAY) / sizeof(unsigned int);
			for (int i = 0; i < prop_size; i++) {
				writel_delay(prop_arr[i], base);
			}
		}

		/* Speed-limit */
		if (pdesc->speed_limit == 0) {
			writel_delay(0xA, base + 8);
		} else if (pdesc->speed_limit == 2) {
			writel_delay(0x5, base + 8);
		} else if (pdesc->speed_limit == 1) {
			writel_delay(0x0, base + 8);
		}

		printf("%s: init phy%lu OK\n", __func__, pdesc->index);

		rtk_phy_power_on(phy);
	} else {
		pr_err("%s: failed to get PHY [%lu]\n", __func__, phy->id);
		return -EINVAL;
	}

	return 0;
}


/* Translate OF phandle and args to PHY instance. */
//static int rtk_phy_of_xlate(struct phy *phy, struct ofnode_phandle_args *args)
//{
//	debug("%s: [%lu] start\n", __func__, phy->id);
//
//	return 0;
//}


static int rtk_get_phy_parameter(struct udevice *dev, ofnode node, struct phy_rtk_desc *desc)
{
	unsigned int drv_level;
	unsigned int prop_size;
	unsigned int *prop_arr;

	if (ofnode_has_property(node, "phy-param")) {
		prop_size = ofnode_read_size(node, "phy-param") / sizeof(unsigned int);
		debug("%s: loading PHY parameters from DTB [%u]\n", __func__, prop_size);
	} else {
		prop_size = sizeof(RTK_PHY_DEFAULT_PARAMS) / sizeof(unsigned int);
		debug("%s: loading default PHY parameters [%u]\n", __func__, prop_size);
	}

	/* Allocate storage for parameter table */
	prop_arr = devm_kzalloc(dev, sizeof(unsigned int) * prop_size, GFP_KERNEL);
	if (!prop_arr) {
		pr_err("%s: failed to allocate PHY parameter array\n", __func__);
		return -ENOMEM;
	}
	/* Copy PHY parameters */
	if (ofnode_has_property(node, "phy-param")) {
		ofnode_read_u32_array(node, "phy-param", prop_arr, prop_size);
	} else {
		memcpy(prop_arr, &RTK_PHY_DEFAULT_PARAMS, sizeof(RTK_PHY_DEFAULT_PARAMS));
	}
	desc->param_size = prop_size;
	desc->param_table = prop_arr;

	if (ofnode_has_property(node, "tx-driving-tbl")) {
		prop_size = ofnode_read_size(node, "tx-driving-tbl") / sizeof(unsigned int);
		debug("%s: loading PHY Tx driving from DTB [%u]\n", __func__, prop_size);
	} else {
		drv_level = RTK_TXDRV_DEFAULT_LEVEL;
		/* Get Tx drive level index */
		ofnode_read_u32(node, "tx-driving", &drv_level);
		/* Check it's a valid index */
		if (drv_level >= (sizeof(RTK_TXDRV_TABLE) / sizeof(*RTK_TXDRV_TABLE)))
			drv_level = RTK_TXDRV_DEFAULT_LEVEL;
		prop_size = sizeof(*RTK_TXDRV_TABLE) / sizeof(unsigned int);
		debug("%s: loading PHY Tx driving from presets [%u]\n", __func__, prop_size);
	}
	prop_arr = devm_kzalloc(dev, sizeof(unsigned int) * prop_size, GFP_KERNEL);
	if (!prop_arr) {
		pr_err("%s: failed to allocate PHY Tx driving array\n", __func__);
		return -ENOMEM;
	}
	if (ofnode_has_property(node, "tx-driving-tbl")) {
		ofnode_read_u32_array(node, "tx-driving-tbl", prop_arr, prop_size);
	} else {
		memcpy(prop_arr, RTK_TXDRV_TABLE[drv_level], sizeof(*RTK_TXDRV_TABLE));
	}
	desc->txdrv_size = prop_size;
	desc->txdrv_table = prop_arr;

	ofnode_read_u32(node, "spread-spectrum", &desc->sprdspc_en);
	ofnode_read_u32(node, "speed-limit", &desc->speed_limit);

	return 0;
}


static int rtk_phy_probe(struct udevice *dev)
{
	struct rtk_phy_priv *priv = dev_get_priv(dev);
	struct clk_bulk clk_bulk;
	struct phy_rtk_desc *phy_desc;
	struct reset_ctl_bulk *rst_bulk;
	ofnode child;
	unsigned int phy_id, cnt = 0;
	int ret;

	debug("%s: start\n", __func__);

	/* Get chip ID/revision */
	priv->chip_id = get_rtk_chip_id();
	priv->chip_revision = get_rtk_chip_revision();

	/* Get register addresses */
	priv->base = dev_read_addr_index_ptr(dev, 0);
	if (!priv->base) {
		pr_err("%s: failed to fetch base address\n", __func__);
		goto rtk_phy_probe_dtb_fail;
	}
	priv->sb2base = dev_read_addr_index_ptr(dev, 1);
	if (!priv->sb2base) {
		pr_err("%s: failed to fetch sb2base address\n", __func__);
		goto rtk_phy_probe_dtb_fail;
	}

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

	/* Get resets associated with PHY controller  */
	rst_bulk = devm_reset_bulk_get(dev);
	debug("%s: found %u PHY resets\n", __func__, rst_bulk->count);
	if (!IS_ERR(rst_bulk) && (priv->chip_id == RTD1619_CPU_ID)) {
		debug("%s: releasing PHY controller reset\n", __func__);
		reset_assert_bulk(rst_bulk);
		reset_deassert_bulk(rst_bulk);
	}

	/* Get number of actual PHYs */
	priv->nphys = ofnode_get_child_count(dev_ofnode(dev));
	debug("%s: found %u PHYs\n", __func__, priv->nphys);
	if (priv->nphys == 0 || priv->nphys > RTK_SATA_PHY_NUMBER) {
		pr_err("%s: error, number of PHYs out of bounds", __func__);
		return -ENODEV;
	}

	/* Store device */
	priv->dev = dev;

	/* Allocate storage for individual PHYs */
	priv->phys = devm_kcalloc(dev, priv->nphys, sizeof(*priv->phys), GFP_KERNEL);
	if (!priv->phys) {
		pr_err("%s: can't allocate for PHYs\n", __func__);
		goto rtk_phy_probe_memalloc_fail;
	}

	/* Iterate over individyal PHYs */
	ofnode_for_each_subnode(child, dev_ofnode(dev)) {
		phy_desc = devm_kzalloc(dev, sizeof(*phy_desc), GFP_KERNEL);
		if (!phy_desc) {
			pr_err("%s: can't allocate for subnode\n", __func__);
			goto rtk_phy_probe_memalloc_fail;
		}

		if (ofnode_read_u32(child, "reg", &phy_id)) {
			pr_err("%s: PHY 'reg' does not exist\n", __func__);
			goto rtk_phy_probe_dtb_fail;
		}
		if (phy_id >= RTK_SATA_PHY_NUMBER) {
			pr_err("%s: invalid PHY 'reg' value\n", __func__);
			goto rtk_phy_probe_dtb_fail;
		}

		/* Get resets associated with PHY */
		phy_desc->rst_bulk = devm_reset_bulk_get_by_node(dev, child);
		debug("%s: [%u] found %u PHY resets\n", __func__, phy_id, phy_desc->rst_bulk->count);

		/* Get PHY parameters */
		ret = rtk_get_phy_parameter(dev, child, phy_desc);
		if (ret < 0) {
			pr_err("%s: failed to get PHY parameters\n", __func__);
			goto rtk_phy_probe_dtb_fail;
		}

		phy_desc->index = phy_id;
		priv->phys[cnt++] = phy_desc;
	}

	return 0;

rtk_phy_probe_dtb_fail:
	pr_err("%s: get resources from dtb failed\n", __func__);
	return -EINVAL;

rtk_phy_probe_memalloc_fail:
	pr_err("%s: can't allocate memory\n", __func__);
	return -ENOMEM;
}


static const struct phy_ops rtk_phy_ops = {
	.init		= rtk_phy_init,
	.power_on	= rtk_phy_power_on,
	.power_off	= rtk_phy_power_off,
//	.of_xlate	= rtk_phy_of_xlate,
};


static const struct udevice_id rtk_phy_ids[] = {
	{ .compatible = "Realtek,rtk-sata-phy" },
	{ }
};


U_BOOT_DRIVER(rtk_phy) = {
	.name = "rtk_phy",
	.id = UCLASS_PHY,
	.of_match = rtk_phy_ids,
	.ops = &rtk_phy_ops,
	.probe = rtk_phy_probe,
	.priv_auto = sizeof(struct rtk_phy_priv),
};
