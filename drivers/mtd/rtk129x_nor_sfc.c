// SPDX-License-Identifier: GPL-2.0+
/*
 * Realtek RTD-129x NOR SFC driver
 *
 * Based on altera_qspi.c (Thomas Chou <thomas@wytron.com.tw>)
 * (C) 2026 Celliwig <celliwig@nym.hush.com>
 */

#include <console.h>
#include <dm.h>
#include <dm/device_compat.h>
#include <errno.h>
#include <fdtdec.h>
#include <fdt_support.h>
#include <flash.h>
#include <log.h>
#include <malloc.h>
#include <spi.h>
#include <time.h>
#include <asm/global_data.h>
#include <asm/io.h>
#include <linux/bitops.h>
#include <linux/delay.h>
#include <linux/mtd/mtd.h>
#include <linux/mtd/spi-nor.h>

/* Include the SPI device info table */
#include "spi/spi-nor-ids.c"

DECLARE_GLOBAL_DATA_PTR;

///* The STATUS register */
//#define QUADSPI_SR_BP0				BIT(2)
//#define QUADSPI_SR_BP1				BIT(3)
//#define QUADSPI_SR_BP2				BIT(4)
//#define QUADSPI_SR_BP2_0			GENMASK(4, 2)
//#define QUADSPI_SR_BP3				BIT(6)
//#define QUADSPI_SR_TB				BIT(5)
//
///*
// * The QUADSPI_MEM_OP register is used to do memory protect and erase operations
// */
//#define QUADSPI_MEM_OP_BULK_ERASE		0x00000001
//#define QUADSPI_MEM_OP_SECTOR_ERASE		0x00000002
//#define QUADSPI_MEM_OP_SECTOR_PROTECT		0x00000003
//
///*
// * The QUADSPI_ISR register is used to determine whether an invalid write or
// * erase operation trigerred an interrupt
// */
//#define QUADSPI_ISR_ILLEGAL_ERASE		BIT(0)
//#define QUADSPI_ISR_ILLEGAL_WRITE		BIT(1)

/* Serial flash controller registers */
struct rtk129x_nor_sfc_regs {
	u32		sfc_opcode;
	u32		sfc_ctrl;
	u32		sfc_sck;
	u32		sfc_ce;
	u32		sfc_wp;
	u32		sfc_pos_latch;

	u32		sfc_wait_wr;
	u32		sfc_en_wr;
	u32		sfc_fast_rd;
	u32		sfc_sck_tap;
	u32		sfc_opcode2;
};

struct rtk129x_nor_sfc_plat {
	struct rtk129x_nor_sfc_regs	*regs;
};

struct rtk129x_nor_sfc_priv {
	void __iomem			*sfcdata_base;
	u64				sfcdata_max_sz;
};

//struct rtk129x_nor_sfc_regs {
//	u32	rd_status;
//	u32	rd_sid;
//	u32	rd_rdid;
//	u32	mem_op;
//	u32	isr;
//	u32	imr;
//	u32	chip_select;
//};

//struct rtk129x_nor_sfc_plat {
//	struct rtk129x_nor_sfc_regs *regs;
//	void *base;
//	unsigned long size;
//};

/* FLASH chips info */
flash_info_t flash_info[CONFIG_SYS_MAX_FLASH_BANKS];
//static uint flash_verbose;

//static void rtk129x_nor_sfc_get_locked_range(struct mtd_info *mtd, loff_t *ofs,
//					 uint64_t *len);

void flash_print_info(flash_info_t *info)
{
//	struct mtd_info *mtd = info->mtd;
//	loff_t ofs;
//	u64 len;
//
//	printf("Altera QSPI flash  Size: %ld MB in %d Sectors\n",
//	       info->size >> 20, info->sector_count);
//	rtk129x_nor_sfc_get_locked_range(mtd, &ofs, &len);
//	printf("  %08lX +%lX", info->start[0], info->size);
//	if (len) {
//		printf(", protected %08llX +%llX",
//		       info->start[0] + ofs, len);
//	}
//	putc('\n');
}

//void flash_set_verbose(uint v)
//{
//	flash_verbose = v;
//}

int flash_erase(flash_info_t *info, int s_first, int s_last)
{
//	struct mtd_info *mtd = info->mtd;
//	struct erase_info instr;
//	int ret;
//
//	memset(&instr, 0, sizeof(instr));
//	instr.mtd = mtd;
//	instr.addr = mtd->erasesize * s_first;
//	instr.len = mtd->erasesize * (s_last + 1 - s_first);
//	flash_set_verbose(1);
//	ret = mtd_erase(mtd, &instr);
//	flash_set_verbose(0);
//	if (ret)
//		return FL_ERR_PROTECTED;
//
//	puts(" done\n");
	return 0;
}

int write_buff(flash_info_t *info, uchar *src, ulong addr, ulong cnt)
{
//	struct mtd_info *mtd = info->mtd;
//	struct udevice *dev = mtd->dev;
//	struct rtk129x_nor_sfc_plat *pdata = dev_get_plat(dev);
//	ulong base = (ulong)pdata->base;
//	loff_t to = addr - base;
//	size_t retlen;
//	int ret;
//
//	ret = mtd_write(mtd, to, cnt, &retlen, src);
//	if (ret)
//		return FL_ERR_PROTECTED;

	return 0;
}

unsigned long flash_init(void)
{
	struct udevice *dev;

	/* probe every MTD device */
	for (uclass_first_device(UCLASS_MTD, &dev);
	     dev;
	     uclass_next_device(&dev)) {
	}

	return flash_info[0].size;
}

static int rtk129x_nor_sfc_erase(struct mtd_info *mtd, struct erase_info *instr)
{
//	struct udevice *dev = mtd->dev;
//	struct rtk129x_nor_sfc_plat *pdata = dev_get_plat(dev);
//	struct rtk129x_nor_sfc_regs *regs = pdata->regs;
//	size_t addr = instr->addr;
//	size_t len = instr->len;
//	size_t end = addr + len;
//	u32 sect;
//	u32 stat;
//	u32 *flash, *last;
//
//	instr->state = MTD_ERASING;
//	addr &= ~(mtd->erasesize - 1); /* get lower aligned address */
//	while (addr < end) {
//		if (ctrlc()) {
//			if (flash_verbose)
//				putc('\n');
//			instr->fail_addr = MTD_FAIL_ADDR_UNKNOWN;
//			instr->state = MTD_ERASE_FAILED;
//			return -EIO;
//		}
//		flash = pdata->base + addr;
//		last = pdata->base + addr + mtd->erasesize;
//		/* skip erase if sector is blank */
//		while (flash < last) {
//			if (readl(flash) != 0xffffffff)
//				break;
//			flash++;
//		}
//		if (flash < last) {
//			sect = addr / mtd->erasesize;
//			sect <<= 8;
//			sect |= QUADSPI_MEM_OP_SECTOR_ERASE;
//			debug("erase %08x\n", sect);
//			writel(sect, &regs->mem_op);
//			stat = readl(&regs->isr);
//			if (stat & QUADSPI_ISR_ILLEGAL_ERASE) {
//				/* erase failed, sector might be protected */
//				debug("erase %08x fail %x\n", sect, stat);
//				writel(stat, &regs->isr); /* clear isr */
//				instr->fail_addr = addr;
//				instr->state = MTD_ERASE_FAILED;
//				return -EIO;
//			}
//			if (flash_verbose)
//				putc('.');
//		} else {
//			if (flash_verbose)
//				putc(',');
//		}
//		addr += mtd->erasesize;
//	}
//	instr->state = MTD_ERASE_DONE;

	return 0;
}

static int rtk129x_nor_sfc_read(struct mtd_info *mtd, loff_t from, size_t len,
			    size_t *retlen, u_char *buf)
{
	struct udevice *dev = mtd->dev;
	struct rtk129x_nor_sfc_plat *plat = dev_get_plat(dev);
	struct rtk129x_nor_sfc_priv *priv = dev_get_priv(dev);
	struct rtk129x_nor_sfc_regs *regs = plat->regs;

	/* Check whether request is too large */
	if ((from + len) > priv->sfcdata_max_sz) {
		dev_err(dev, "error, SFC read request too large!!!\n");
		return -EINVAL;
	}

	/* Ensure SPI ROM is in read mode */
	sync();
	__raw_writel(0x00000003, &regs->sfc_opcode);		// Switch flash to read mode
	__raw_writel(0x00000018, &regs->sfc_ctrl);		// Command cycle
	sync();

	memcpy_fromio(buf, priv->sfcdata_base + from, len);
	*retlen = len;

	return 0;
}

static int rtk129x_nor_sfc_write(struct mtd_info *mtd, loff_t to, size_t len,
			     size_t *retlen, const u_char *buf)
{
//	struct udevice *dev = mtd->dev;
//	struct rtk129x_nor_sfc_plat *pdata = dev_get_plat(dev);
//	struct rtk129x_nor_sfc_regs *regs = pdata->regs;
//	u32 stat;
//
//	memcpy_toio(pdata->base + to, buf, len);
//	/* check whether write triggered a illegal write interrupt */
//	stat = readl(&regs->isr);
//	if (stat & QUADSPI_ISR_ILLEGAL_WRITE) {
//		/* write failed, sector might be protected */
//		debug("write fail %x\n", stat);
//		writel(stat, &regs->isr); /* clear isr */
//		return -EIO;
//	}
//	*retlen = len;

	return 0;
}

static void rtk129x_nor_sfc_sync(struct mtd_info *mtd)
{
}

//static void rtk129x_nor_sfc_get_locked_range(struct mtd_info *mtd, loff_t *ofs,
//					 uint64_t *len)
//{
//	struct udevice *dev = mtd->dev;
//	struct rtk129x_nor_sfc_plat *pdata = dev_get_plat(dev);
//	struct rtk129x_nor_sfc_regs *regs = pdata->regs;
//	int shift0 = ffs(QUADSPI_SR_BP2_0) - 1;
//	int shift3 = ffs(QUADSPI_SR_BP3) - 1 - 3;
//	u32 stat = readl(&regs->rd_status);
//	unsigned pow = ((stat & QUADSPI_SR_BP2_0) >> shift0) |
//		((stat & QUADSPI_SR_BP3) >> shift3);
//
//	*ofs = 0;
//	*len = 0;
//	if (pow) {
//		*len = mtd->erasesize << (pow - 1);
//		if (*len > mtd->size)
//			*len = mtd->size;
//		if (!(stat & QUADSPI_SR_TB))
//			*ofs = mtd->size - *len;
//	}
//}

static int rtk129x_nor_sfc_lock(struct mtd_info *mtd, loff_t ofs, uint64_t len)
{
//	struct udevice *dev = mtd->dev;
//	struct rtk129x_nor_sfc_plat *pdata = dev_get_plat(dev);
//	struct rtk129x_nor_sfc_regs *regs = pdata->regs;
//	u32 sector_start, sector_end;
//	u32 num_sectors;
//	u32 mem_op;
//	u32 sr_bp;
//	u32 sr_tb;
//
//	num_sectors = mtd->size / mtd->erasesize;
//	sector_start = ofs / mtd->erasesize;
//	sector_end = (ofs + len) / mtd->erasesize;
//
//	if (sector_start >= num_sectors / 2) {
//		sr_bp = fls(num_sectors - 1 - sector_start) + 1;
//		sr_tb = 0;
//	} else if (sector_end < num_sectors / 2) {
//		sr_bp = fls(sector_end) + 1;
//		sr_tb = 1;
//	} else {
//		sr_bp = 15;
//		sr_tb = 0;
//	}
//
//	mem_op = (sr_tb << 12) | (sr_bp << 8);
//	mem_op |= QUADSPI_MEM_OP_SECTOR_PROTECT;
//	debug("lock %08x\n", mem_op);
//	writel(mem_op, &regs->mem_op);

	return 0;
}

static int rtk129x_nor_sfc_unlock(struct mtd_info *mtd, loff_t ofs, uint64_t len)
{
//	struct udevice *dev = mtd->dev;
//	struct rtk129x_nor_sfc_plat *pdata = dev_get_plat(dev);
//	struct rtk129x_nor_sfc_regs *regs = pdata->regs;
//	u32 mem_op;
//
//	mem_op = QUADSPI_MEM_OP_SECTOR_PROTECT;
//	debug("unlock %08x\n", mem_op);
//	writel(mem_op, &regs->mem_op);

	return 0;
}

static const struct flash_info *rtk129x_nor_sfc_identify(struct udevice *dev)
{
	struct rtk129x_nor_sfc_plat *plat = dev_get_plat(dev);
	struct rtk129x_nor_sfc_priv *priv = dev_get_priv(dev);
	struct rtk129x_nor_sfc_regs *regs = plat->regs;
	const struct flash_info *info;
	u32 id;
	u8 *id_ptr = (u8 *) &id;

	/* Setup control edge */
	__raw_writel(0x001A1307, &regs->sfc_ce);

	/* Read manufacture & device ID */
	__raw_writel(0x0000009f, &regs->sfc_opcode);
	__raw_writel(0x00000010, &regs->sfc_ctrl);
	sync();
	id = __raw_readl(priv->sfcdata_base);

	/* Scan for device id */
	info = spi_nor_ids;
	for (; info->name; info++) {
		if (info->id_len) {
			if (!memcmp(info->id, id_ptr, info->id_len))
				return info;
		}
	}

	dev_err(dev, "unrecognized JEDEC id bytes: %02x, %02x, %02x\n",
		id_ptr[0], id_ptr[1], id_ptr[2]);
	return ERR_PTR(-ENODEV);
}

static int rtk129x_nor_sfc_probe(struct udevice *dev)
{
	//struct rtk129x_nor_sfc_plat *plat = dev_get_plat(dev);
	struct rtk129x_nor_sfc_priv *priv = dev_get_priv(dev);
	//struct rtk129x_nor_sfc_regs *regs = plat->regs;
	const struct flash_info *flash_id_info;
	struct mtd_info *mtd;
	unsigned long base = (unsigned long) priv->sfcdata_base;
	flash_info_t *flash = &flash_info[0];

	/* Identify device */
	flash_id_info = rtk129x_nor_sfc_identify(dev);
	if (IS_ERR_OR_NULL(flash_id_info)) {
		dev_err(dev, "failed to initialise driver\n");
		return -ENODEV;
	}

	/* Check whether device is too big */
	/* ToDo: Driver currently only supports upto 16MB devices, need to add 4 byte address support */
	if ((flash_id_info->sector_size * flash_id_info->n_sectors) > priv->sfcdata_max_sz) {
		dev_err(dev, "error, flash ROM device too large!!!\n");
		return -ENODEV;
	}

	mtd = dev_get_uclass_priv(dev);
	mtd->dev = dev;
	mtd->name		= "nor0";
	mtd->type		= MTD_NORFLASH;
	mtd->flags		= MTD_CAP_NORFLASH;
	mtd->size		= flash_id_info->sector_size * flash_id_info->n_sectors;
	mtd->writesize		= 1;
	mtd->writebufsize	= mtd->writesize;
	mtd->_erase		= rtk129x_nor_sfc_erase;
	mtd->_read		= rtk129x_nor_sfc_read;
	mtd->_write		= rtk129x_nor_sfc_write;
	mtd->_sync		= rtk129x_nor_sfc_sync;
	mtd->_lock		= rtk129x_nor_sfc_lock;
	mtd->_unlock		= rtk129x_nor_sfc_unlock;
	mtd->numeraseregions	= 0;
	mtd->erasesize		= flash_id_info->sector_size;
	if (add_mtd_device(mtd))
		return -ENOMEM;

	flash->mtd		= mtd;
	flash->size		= mtd->size;
	flash->sector_count	= flash_id_info->sector_size;
	flash->flash_id		= *flash_id_info->id;
	flash->start[0]		= base;
	for (int i = 1; i < flash->sector_count; i++)
		flash->start[i] = flash->start[i - 1] + mtd->erasesize;
	gd->bd->bi_flashstart = base;

	return 0;
}

static int rtk129x_nor_sfc_of_to_plat(struct udevice *dev)
{
	struct rtk129x_nor_sfc_plat *plat = dev_get_plat(dev);
	struct rtk129x_nor_sfc_priv *priv = dev_get_priv(dev);

	/* Get pointer to registers */
	plat->regs = map_physmem(devfdt_get_addr_index(dev, 0),
					sizeof(struct rtk129x_nor_sfc_regs),
					MAP_NOCACHE);
	if (!plat->regs) {
		dev_err(dev, "failed to map RTK129x SFC registers\n");
		return -EINVAL;
	}

	/* Get pointer to memory mapped SFC ROM data */
	priv->sfcdata_base = map_physmem(devfdt_get_addr_size_index(dev, 1, &priv->sfcdata_max_sz),
						priv->sfcdata_max_sz,
						MAP_NOCACHE);
	if (!priv->sfcdata_base) {
		dev_err(dev, "failed to map RTK129x SFC base\n");
		return -EINVAL;
	}

	/* Copied from cmd_rtkspi.c */
	__raw_writel(0x001A1307, &plat->regs->sfc_ce);		// setup control edge
	mdelay(100);
	__raw_writel(0x00000000, &plat->regs->sfc_wp);		// Disable hardware potection

	return 0;
}

static const struct udevice_id rtk129x_nor_sfc_ids[] = {
	{ .compatible = "rtd129x,nor-sfc" },
	{}
};

U_BOOT_DRIVER(rtk129x_nor_sfc) = {
	.name		= "rtk129x_nor_sfc",
	.id		= UCLASS_MTD,
	.of_match	= rtk129x_nor_sfc_ids,
	.of_to_plat	= rtk129x_nor_sfc_of_to_plat,
	.plat_auto	= sizeof(struct rtk129x_nor_sfc_plat),
	.priv_auto	= sizeof(struct rtk129x_nor_sfc_priv),
	.probe		= rtk129x_nor_sfc_probe,
};
