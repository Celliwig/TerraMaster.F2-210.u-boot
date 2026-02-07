// SPDX-License-Identifier: GPL-2.0+
// (C) 2026 Celliwig <celliwig@nym.hush.com>
//

#include <clk-uclass.h>
#include <dm.h>
#include <linux/clk-provider.h>


#define CGC_HW_USE_WRITE_EN	0x1
#define CGC_ID_INC		0x20


/* Structure to store dataa for the main CGC controller */
struct rtk_cgc_priv {
	unsigned long cgc_id;
};


/* Globals */
/* ID assign to each cgc block */
static unsigned long cgc_id_store = 0;


static int rtk_clk_of_xlate(struct clk *clk, struct ofnode_phandle_args *args)
{
	struct rtk_cgc_priv *priv = dev_get_priv(clk->dev);

	if (args->args_count != 1) {
		pr_err("%s: invalid args_count: %d\n", __func__, args->args_count);
		return -EINVAL;
	}

	if (args->args_count) {
		clk->id = args->args[0] + priv->cgc_id + 1;
	} else {
		clk->id = 0;
	}

	pr_debug("%s: clk->id: %ld -> %ld\n", __func__, args->args[0], clk->id);
printf("%s: clk->id: %ld -> %ld\n", __func__, args->args[0], clk->id);

	return 0;
}


static int rtk_cgc_probe(struct udevice *dev)
{
	struct rtk_cgc_priv *priv = dev_get_priv(dev);
	struct clk *clk_gate;
	struct clk_ops *ops;
	fdt_addr_t addr;
	void __iomem *base;
	const char *clk_name, *clk_name_parent = NULL;
	int clk_output_names_cnt, flags = 0;
	int idx, rtn;

	/* Get register address */
	addr = dev_read_addr(dev);
	if (addr == FDT_ADDR_T_NONE)
		return -EINVAL;
	base = (void __iomem *) addr;

	/* Get parent oscillator name */
	clk_name_parent = dev_read_name(dev);
	pr_debug("%s: initialising: %s\n", __func__, clk_name_parent);

	/* Check whether hardware implements a write enable bit */
	if (dev_read_size(dev, "has-write-en") >= 0)
		flags |= CGC_HW_USE_WRITE_EN;

	/* Get clock outputs count */
	clk_output_names_cnt = dev_read_string_count(dev, "clock-output-names");
	pr_debug("%s: Found %u outputs\n", __func__, clk_output_names_cnt);

	/* Iterate through defined clock outputs */
	for (int i = 0; i < clk_output_names_cnt; i++) {
		/* Read clock output name */
		rtn = dev_read_string_index(dev, "clock-output-names", i, &clk_name);
		if (rtn < 0) {
			pr_err("%s: failed to get 'clock-output-names', index: %u\n", __func__, i);
			return rtn;
		}

		/* Calculate bit number */
		idx = !!(flags & CGC_HW_USE_WRITE_EN) ? i * 2 : i;

		/* Register clock gate */
		clk_gate = clk_register_gate(dev, clk_name,
					clk_name_parent,
					0,
					base,
					i, 0, NULL);
		if (IS_ERR(clk_gate)) {
			pr_err("%s: failed to register gate clock %s: %d\n", __func__, clk_name, (int) PTR_ERR(clk_gate));
			return PTR_ERR(clk_gate);
		}
		/* Update clock ID */
		clk_gate->id = cgc_id_store + i + 1;
		/* Add CGC data to clock */
		clk_gate->data = cgc_id_store;

		pr_debug("%s: registered clock: %s[0x%x]	output: %s	ID: %u		CGC ID: %u\n", __func__, clk_name_parent, base, clk_name, clk_gate->id, clk_gate->data);
	}

	/* Store CGC ID for of_xlate */
	priv->cgc_id = cgc_id_store;
	/* Increment CGC ID for the next device */
	cgc_id_store += CGC_ID_INC;

	return 0;
}


static const struct udevice_id rtk_cgc_match[] = {
	{ .compatible = "realtek,clock-gate-controller", },
	{ /* sentinel */ },
};


static const struct clk_ops rtk_cgc_ops = {
	.of_xlate	= rtk_clk_of_xlate,
};


U_BOOT_DRIVER(rtk_cgc) = {
	.name		= "rtk-cgc",
	.id		= UCLASS_CLK,
	.of_match	= rtk_cgc_match,
	.probe		= rtk_cgc_probe,
	.priv_auto	= sizeof(struct rtk_cgc_priv),
	.ops		= &rtk_cgc_ops,
//	.flags		= DM_FLAG_PRE_RELOC,
};
