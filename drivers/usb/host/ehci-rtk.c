// SPDX-License-Identifier: GPL-2.0
/*
 * Realtek specific glue layer for EHCI controller (based on ehci-zynq.c)
 */

#include <dm.h>
#include <usb.h>
//#include <asm/arch/hardware.h>
//#include <asm/arch/sys_proto.h>
#include <asm/io.h>
#include <usb/ehci-ci.h>
//#include <usb/ulpi.h>

#include "ehci.h"

struct rtk_ehci_priv {
	struct ehci_ctrl ehcictrl;
	struct usb_ehci *ehci;
};

static int ehci_rtk_of_to_plat(struct udevice *dev)
{
	struct rtk_ehci_priv *priv = dev_get_priv(dev);

	priv->ehci = dev_read_addr_ptr(dev);
	if (!priv->ehci)
		return -EINVAL;

	return 0;
}

static int ehci_rtk_probe(struct udevice *dev)
{
	struct usb_plat *plat = dev_get_plat(dev);
	struct rtk_ehci_priv *priv = dev_get_priv(dev);
	struct ehci_hccr *hccr;
	struct ehci_hcor *hcor;
//	struct ulpi_viewport ulpi_vp;
//	/* Used for writing the ULPI data address */
//	struct ulpi_regs *ulpi = (struct ulpi_regs *)0;
//	int ret;

	debug("%s: start\n", __func__);

	hccr = (struct ehci_hccr *) priv->ehci;
	hcor = (struct ehci_hcor *) ((uint64_t) hccr + HC_LENGTH(ehci_readl(&hccr->cr_capbase)));

//	ulpi_vp.viewport_addr = (u32)&priv->ehci->ulpi_viewpoint;
//	ulpi_vp.port_num = 0;
//
//	ret = ulpi_init(&ulpi_vp);
//	if (ret) {
//		puts("zynq ULPI viewport init failed\n");
//		return -1;
//	}
//
//	/* ULPI set flags */
//	ulpi_write(&ulpi_vp, &ulpi->otg_ctrl,
//		   ULPI_OTG_DP_PULLDOWN | ULPI_OTG_DM_PULLDOWN |
//		   ULPI_OTG_EXTVBUSIND);
//	ulpi_write(&ulpi_vp, &ulpi->function_ctrl,
//		   ULPI_FC_FULL_SPEED | ULPI_FC_OPMODE_NORMAL |
//		   ULPI_FC_SUSPENDM);
//	ulpi_write(&ulpi_vp, &ulpi->iface_ctrl, 0);
//
//	/* Set VBus */
//	ulpi_write(&ulpi_vp, &ulpi->otg_ctrl_set,
//		   ULPI_OTG_DRVVBUS | ULPI_OTG_DRVVBUS_EXT);

	debug("%s: register EHCI controller:	HCCR: 0x%p	HCOR: 0x%p\n", __func__, hccr, hcor);
	return ehci_register(dev, hccr, hcor, NULL, 0, plat->init_type);
}


static const struct udevice_id ehci_rtk_ids[] = {
	{ .compatible = "Realtek,rtd129x-ehci" },
	{ }
};


U_BOOT_DRIVER(ehci_rtk) = {
	.name		= "ehci_rtk",
	.id		= UCLASS_USB,
	.of_match	= ehci_rtk_ids,
	.of_to_plat	= ehci_rtk_of_to_plat,
	.probe		= ehci_rtk_probe,
	.remove		= ehci_deregister,
	.ops		= &ehci_usb_ops,
	.plat_auto	= sizeof(struct usb_plat),
	.priv_auto	= sizeof(struct rtk_ehci_priv),
	.flags		= DM_FLAG_ALLOC_PRIV_DMA,
};
