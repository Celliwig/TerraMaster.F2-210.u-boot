// SPDX-License-Identifier: GPL-2.0+
// (C) 2026 Celliwig <celliwig@nym.hush.com>
//
// FixMe: Need to add support for DT option 'has-write-en'

#include <asm/io.h>
#include <dm.h>
#include <reset-uclass.h>


struct rtk_reset_priv {
	void __iomem	*base;
};


static int rtk_reset_deassert(struct reset_ctl *rst)
{
	struct rtk_reset_priv *priv = dev_get_priv(rst->dev);
	u32 val_old, val_new;

	val_old = readl(priv->base);
	val_new = val_old | BIT(rst->id);
	writel(val_new, priv->base);

	debug("%s:	base: 0x%p		id: %u		old: 0x%08x		new: 0x%08x\n", __func__, priv->base, rst->id, val_old, val_new);

	return 0;
}


static int rtk_reset_assert(struct reset_ctl *rst)
{
	struct rtk_reset_priv *priv = dev_get_priv(rst->dev);
	u32 val_old, val_new;

	val_old = readl(priv->base);
	val_new = val_old & ~BIT(rst->id);
	writel(val_new, priv->base);

	debug("%s:	base: 0x%p		id: %u		old: 0x%08x		new: 0x%08x\n", __func__, priv->base, rst->id, val_old, val_new);

	return 0;
}


static int rtk_reset_probe(struct udevice *dev)
{
	struct rtk_reset_priv *priv = dev_get_priv(dev);

	priv->base = dev_remap_addr(dev);
	if (!priv->base)
		return -ENOMEM;

	return 0;
}


static const struct reset_ops rtk_reset_ops = {
	.rst_assert = rtk_reset_assert,
	.rst_deassert = rtk_reset_deassert,
};


static const struct udevice_id rtk_reset_ids[] = {
	{ .compatible = "realtek,reset-controller" },
	{ }
};


U_BOOT_DRIVER(rtk_reset) = {
	.name		= "rtk_reset",
	.id		= UCLASS_RESET,
	.of_match	= rtk_reset_ids,
	.ops		= &rtk_reset_ops,
	.probe		= rtk_reset_probe,
	.priv_auto	= sizeof(struct rtk_reset_priv),
};
