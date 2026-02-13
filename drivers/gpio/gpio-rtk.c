// SPDX-License-Identifier: GPL-2.0+
// (C) 2026 Celliwig <celliwig@nym.hush.com>
//


#include <asm/io.h>
#include <asm/gpio.h>
#include <dm.h>


/************************************************************************/
/* Copied from Realtek Linux GPIO driver, gpio-rtd129x.c		*/
/* Copyright (c) 2017 Realtek Semiconductor Corp.			*/

/* GP_REG_TYPE */
enum {
	GP_REG_UMSK_ISR_GPA = 0,
	GP_REG_UMSK_ISR_GPDA,
	GP_REG_DIR,
	GP_REG_DATO,
	GP_REG_DATI,
	GP_REG_IE,
	GP_REG_DP
};


#define GPIO_REG_OFST(id)		(id >> 5)		// (id/32)
#define GPIO_REG_BIT(id)		(id & 0x1F)		// id % 32

#define GPIO_REG_ARRAY_SIZE		4
#define UNKNOW_OFFSET			0xFFFF


struct rtk_gpio_groups {
	const char	*group_name;
	u32		group_index;
	u32		reg_dir_off[GPIO_REG_ARRAY_SIZE];
	u32		reg_dato_off[GPIO_REG_ARRAY_SIZE];
	u32		reg_dati_off[GPIO_REG_ARRAY_SIZE];
};


/* intc mux tempary define the first irq number in this mux is 160 */
static const struct rtk_gpio_groups rtk_gpio_grps_array[] = {
	{
		.group_name = "rtk_misc_gpio",
		.group_index = 0,
		.reg_dir_off = {0x00, 0x04, 0x08, 0x0c},			/* MIS_GP0DIR, GP1DIR, GP2DIR, GP3DIR */
		.reg_dato_off = {0x10, 0x14, 0x18, 0x1c},			/* MIS_GP0DATO, GP1DATO, GP2DATO, GP3DATO */
		.reg_dati_off = {0x20, 0x24, 0x28, 0x2c},			/* MIS_GP0DATI, GP1DATI, GP2DATI, GP3DATI */
	},
	{
		.group_name = "rtk_iso_gpio",
		.group_index = 1,
		.reg_dir_off = {0x00, 0x18},					/* ISO_GPDIR, GPDIR_1 */
		.reg_dato_off = {0x04, 0x1c},					/* ISO_GPDATO, GPDATO_1 */
		.reg_dati_off = {0x08, 0x20},					/* ISO_GPDATI, GPDATI_1 */
	}
};
static const u32 rtk_gpio_ngroups = ARRAY_SIZE(rtk_gpio_grps_array);


static u32 gpio_get_reg_offset(u32 group_index, u32 reg_type, u32 pin)
{
	u32 reg_index, reg_offset = UNKNOW_OFFSET;
	const struct rtk_gpio_groups *p_rtk_gpio_grp = NULL;

	reg_index = GPIO_REG_OFST(pin);

	if (reg_index >= GPIO_REG_ARRAY_SIZE)
		return reg_offset;

	if (group_index < rtk_gpio_ngroups)
		p_rtk_gpio_grp = &rtk_gpio_grps_array[group_index];

	if (!p_rtk_gpio_grp)
		return reg_offset;

	switch (reg_type) {
	case GP_REG_DIR:
		reg_offset = p_rtk_gpio_grp->reg_dir_off[reg_index];
		break;
	case GP_REG_DATO:
		reg_offset = p_rtk_gpio_grp->reg_dato_off[reg_index];
		break;
	case GP_REG_DATI:
		reg_offset = p_rtk_gpio_grp->reg_dati_off[reg_index];
		break;
	default:
		pr_err("%s: unknown register type\n", __func__);
	}

	return reg_offset;
}

/***********************************************************************/


struct rtk_gpio_priv {
	const char *		name;
	void __iomem		*irq_regs_base;
	void __iomem		*gpio_regs_base;
	u32			group_index;
	u32			gpio_numbers;
	u32			gpio_base;
};


/* Get GPIO direction In/Out */
static int rtk_gpio_get_function(struct udevice *dev, unsigned offset)
{
	struct rtk_gpio_priv *priv = dev_get_priv(dev);
	enum gpio_func_t dir;
	u32 dir_offset, regval;
	u32 mask = 1 << (offset % 32);

	//printf("%s: offset(%u)\n", __func__, offset);

	dir_offset = gpio_get_reg_offset(priv->group_index, GP_REG_DIR, offset);
	regval = __raw_readl((priv->gpio_regs_base) + dir_offset);
	dir = (regval & mask) ? GPIOF_OUTPUT : GPIOF_INPUT;

	return dir;
}


/* Get GPIO pin value */
static int rtk_gpio_get_value(struct udevice *dev, unsigned offset)
{
	struct rtk_gpio_priv *priv = dev_get_priv(dev);
	u32 gpio_offset, value;
	u32 mask = 1 << (offset % 32);

	//printf("%s: offset(%u)\n", __func__, offset);

	if (rtk_gpio_get_function(dev, offset) == GPIOF_OUTPUT) {
		/* Direction: out */
		gpio_offset = gpio_get_reg_offset(priv->group_index, GP_REG_DATO, offset);
		value = !!(__raw_readl((void *) priv->gpio_regs_base + gpio_offset) & mask);
	} else {
		/* Direction: in */
		gpio_offset = gpio_get_reg_offset(priv->group_index, GP_REG_DATI, offset);
		value = !!(__raw_readl((void *) priv->gpio_regs_base + gpio_offset) & mask);
	}

	return value;
}


/* Write GPIO OUT value to pin 'gpio' */
static int rtk_gpio_set_value(struct udevice *dev, unsigned offset, int value)
{
	struct rtk_gpio_priv *priv = dev_get_priv(dev);
	u32 gpio_offset, regval;
	u32 mask = 1 << (offset % 32);

	//printf("%s: offset: %u := %u\n", __func__, offset, value);

	gpio_offset = gpio_get_reg_offset(priv->group_index, GP_REG_DATO, offset);
	regval = __raw_readl((void *) priv->gpio_regs_base + gpio_offset) & ~mask;
	if (value) {
		__raw_writel(regval | mask, (void *) priv->gpio_regs_base + gpio_offset);
	} else {
		__raw_writel(regval, (void *) priv->gpio_regs_base + gpio_offset);
	}

	return 0;
}


/* Set GPIO port direction and output state */
static int rtk_gpio_set_flags(struct udevice *dev, unsigned int offset, ulong flags)
{
	struct rtk_gpio_priv *priv = dev_get_priv(dev);
	u32 dir_offset, regval;
	u32 mask = 1 << (offset % 32);
	ulong supported_mask = GPIOD_MASK_DIR;

	//printf("%s: start\n", __func__);

	if (flags & ~supported_mask) {
		printf("%s: unsupported flag: %u\n", __func__, flags);
		return -EINVAL;
	}

	dir_offset = gpio_get_reg_offset(priv->group_index, GP_REG_DIR, offset);
	regval = __raw_readl((void *) priv->gpio_regs_base + dir_offset);
	if (flags & GPIOD_IS_OUT) {
		regval |= mask;
	} else if (flags & GPIOD_IS_IN) {
		regval &= ~mask;
	}
	__raw_writel(regval, (void *) priv->gpio_regs_base + dir_offset);

	if (flags & GPIOD_IS_OUT)
		rtk_gpio_set_value(dev, offset, flags & GPIOD_IS_OUT_ACTIVE);

	return 0;
}


/* Get GPIO port direction */
static int rtk_gpio_get_flags(struct udevice *dev, unsigned int offset, ulong *flagsp)
{
	struct rtk_gpio_priv *priv = dev_get_priv(dev);
	ulong dir_flags = 0;

	//printf("%s: start\n", __func__);

	if (rtk_gpio_get_function(dev, offset) == GPIOF_OUTPUT) {
		dir_flags |= GPIOD_IS_OUT;

		if (rtk_gpio_get_value(dev, offset))
			dir_flags |= GPIOD_IS_OUT_ACTIVE;
	} else {
		dir_flags |= GPIOD_IS_IN;
	}

	*flagsp = dir_flags;

	return 0;
}


static int rtk_gpio_xlate(struct udevice *dev, struct gpio_desc *desc, struct ofnode_phandle_args *args)
{
	printf("%s: start\n", __func__);

//	desc->offset = args->args[0];
//
//	if (args->args[1] & GPIO_ACTIVE_LOW)
//		desc->flags = GPIOD_ACTIVE_LOW;
//	else
//		desc->flags = 0;
	return 0;
}


static const struct dm_gpio_ops rtk_gpio_ops = {
	.get_value		= rtk_gpio_get_value,
	.set_value		= rtk_gpio_set_value,
	.get_function		= rtk_gpio_get_function,
	.set_flags		= rtk_gpio_set_flags,
	.get_flags		= rtk_gpio_get_flags,
	.xlate			= rtk_gpio_xlate,
};


static int rtk_gpio_probe(struct udevice *dev)
{
	struct gpio_dev_priv *uc_priv = dev_get_uclass_priv(dev);
	struct rtk_gpio_priv *priv = dev_get_priv(dev);
	const struct rtk_gpio_groups *p_rtk_gpio_grp = NULL;
	ofnode node = dev_ofnode(dev);

	//printf("%s: start\n", __func__);

	/* Initialise storage */
	memset(priv, 0, sizeof(struct rtk_gpio_priv));

	/* Set bank name */
	//printf("%s: node name = [%s]\n", __func__, ofnode_get_name(node));
	uc_priv->bank_name = ofnode_get_name(node);
	priv->name = ofnode_get_name(node);

	/* Get controller properties */
	if (ofnode_read_u32(node, "Realtek,gpio_numbers", &priv->gpio_numbers)) {
		pr_err("%s: could not find property 'Realtek,gpio_numbers'\n", __func__);
		return -EINVAL;
	}
	if (ofnode_read_u32(node, "Realtek,gpio_base", &priv->gpio_base)) {
		pr_err("%s: could not find property 'Realtek,gpio_base'\n", __func__);
		return -EINVAL;
	}
	uc_priv->gpio_count = priv->gpio_numbers;

	/* Identify controller */
	for (int i = 0; i < rtk_gpio_ngroups; i++) {
		if (strncmp(rtk_gpio_grps_array[i].group_name, priv->name, strlen(rtk_gpio_grps_array[i].group_name)) == 0) {
			p_rtk_gpio_grp = &rtk_gpio_grps_array[i];
		}
	}
	/* Check that controller has been found */
	if (!p_rtk_gpio_grp) {
		pr_err("%s: unknown controller\n", __func__);
		return -EINVAL;
	}
	priv->group_index = p_rtk_gpio_grp->group_index;

	/* Get memory addresses */
	priv->irq_regs_base = dev_read_addr_index_ptr(dev, 0);
	if (!priv->irq_regs_base) {
		pr_err("%s: unable to map irq_regs_base registers\n", __func__);
		return -EINVAL;
	}
	priv->gpio_regs_base = dev_read_addr_index_ptr(dev, 1);
	if (!priv->gpio_regs_base) {
		pr_err("%s: unable to map gpio_regs_base registers\n", __func__);
		return -EINVAL;
	}

	//printf("%s:	irq: %p		gpio: %p\n", __func__, priv->irq_regs_base, priv->gpio_regs_base);

//	/* Initial default gpios */
//	set_default_gpio(node);

	return 0;
}


static const struct udevice_id rtk_gpio_ids[] = {
	{.compatible = "realtek,rtk-misc-gpio-irq-mux",},
	{.compatible = "realtek,rtk-iso-gpio-irq-mux",},
	{ }
};


U_BOOT_DRIVER(gpio_rtk) = {
	.name		= "gpio-rtk",
	.id		= UCLASS_GPIO,
	.of_match	= rtk_gpio_ids,
	.ops		= &rtk_gpio_ops,
	.probe		= rtk_gpio_probe,
	.priv_auto	= sizeof(struct rtk_gpio_priv),
};
