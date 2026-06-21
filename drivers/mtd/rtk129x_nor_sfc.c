// SPDX-License-Identifier: GPL-2.0+
/*
 * Realtek RTD-129x NOR SFC driver
 *
 * Based on altera_qspi.c (Thomas Chou <thomas@wytron.com.tw>)
 * Based on cmd_rtkspi.c
 * Based on rtk_sfc.c
 *
 * (C) 2026 Celliwig <celliwig@nym.hush.com>
 *
 * ToDo: Implement 4 byte addressing for ROMs with size >32MB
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

#define SFC_SYNC \
	do { \
		asm volatile("DMB SY" : : : "memory"); \
		__raw_writel(0x00, 0x9801a020); \
		asm volatile("DMB SY" : : : "memory"); \
	} while(0)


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

/* FLASH chips info */
flash_info_t flash_info[CONFIG_SYS_MAX_FLASH_BANKS];
static uint flash_verbose;

void flash_print_info(flash_info_t *info)
{
	printf("Realtek SFC:	Size: %ld MB in %d Sectors\n",
	       info->size >> 20, info->sector_count);
	printf("	0x%08lX +0x%lX\n", info->start[0], info->size);
}

void flash_set_verbose(uint v)
{
	flash_verbose = v;
}

int flash_erase(flash_info_t *info, int s_first, int s_last)
{
	struct mtd_info *mtd = info->mtd;
	struct erase_info instr;
	int ret;

	memset(&instr, 0, sizeof(instr));
	instr.mtd = mtd;
	instr.addr = mtd->erasesize * s_first;
	instr.len = mtd->erasesize * (s_last + 1 - s_first);

	flash_set_verbose(1);
	ret = mtd_erase(mtd, &instr);
	flash_set_verbose(0);
	if (ret)
		return FL_ERR_PROTECTED;
	puts(" done\n");

	return 0;
}

int write_buff(flash_info_t *info, uchar *src, ulong addr, ulong cnt)
{
	struct mtd_info *mtd = info->mtd;
	struct udevice *dev = mtd->dev;
	//struct rtk129x_nor_sfc_plat *pdata = dev_get_plat(dev);
	struct rtk129x_nor_sfc_priv *priv = dev_get_priv(dev);
	ulong base = (ulong) priv->sfcdata_base;
	loff_t to = addr - base;
	size_t retlen;
	int ret;

	ret = mtd_write(mtd, to, cnt, &retlen, src);
	if (ret)
		return FL_ERR_PROTECTED;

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

static int rtk129x_nor_sfc_read_mode(struct mtd_info *mtd)
{
	struct udevice *dev = mtd->dev;
	struct rtk129x_nor_sfc_plat *plat = dev_get_plat(dev);
	struct rtk129x_nor_sfc_regs *regs = plat->regs;

	/* Switch SPI ROM to read mode */
	SFC_SYNC;
	__raw_writel(0x00000003, &regs->sfc_opcode);		// Switch flash to read mode
	__raw_writel(0x00000018, &regs->sfc_ctrl);		// Command cycle
	SFC_SYNC;

	return 0;
}

static int rtk129x_nor_sfc_read(struct mtd_info *mtd, loff_t from, size_t len,
			    size_t *retlen, u_char *buf)
{
	struct udevice *dev = mtd->dev;
	struct rtk129x_nor_sfc_priv *priv = dev_get_priv(dev);

	/* Check whether request is too large */
	if ((from + len) > priv->sfcdata_max_sz) {
		dev_err(dev, "error, SFC read request too large!!!\n");
		return -EINVAL;
	}

	/* Ensure SPI ROM is in read mode */
	rtk129x_nor_sfc_read_mode(mtd);

	memcpy_fromio(buf, priv->sfcdata_base + from, len);
	*retlen = len;

	return 0;
}

static int rtk129x_nor_sfc_write(struct mtd_info *mtd, loff_t to, size_t len,
			     size_t *retlen, const u_char *buf)
{
	struct udevice *dev = mtd->dev;
	struct rtk129x_nor_sfc_plat *pdata = dev_get_plat(dev);
	struct rtk129x_nor_sfc_priv *priv = dev_get_priv(dev);
	struct rtk129x_nor_sfc_regs *regs = pdata->regs;

	//if (flash_verbose)
	//	printf("%s: writing data:	src: 0x%p	to: 0x%08llx	size: 0x%08lx\n", __func__, buf, to, len);

	__raw_writel(0x00000106, &regs->sfc_en_wr);
	__raw_writel(0x00000105, &regs->sfc_wait_wr);
	__raw_writel(0x001A1307, &regs->sfc_ce);

	/* Issue write command */
	__raw_writel(0x00000002, &regs->sfc_opcode);
	__raw_writel(0x00000018, &regs->sfc_ctrl);
	SFC_SYNC;

	/* Need this or rbus will hang */
	mdelay(2);

	/* Copy data to ROM */
	memcpy_toio(priv->sfcdata_base + to, buf, len);

	/* Use RDSR to make sure the operation is completed */
	do {
		SFC_SYNC;
		__raw_writel(0x00000005, &regs->sfc_opcode);		/* RDSR */
		__raw_writel(0x00000010, &regs->sfc_ctrl);		/* dataen = 1, adren = 0, dmycnt = 0 */
		SFC_SYNC;
	} while ((*(volatile unsigned char *)priv->sfcdata_base) & 0x1);
	*retlen = len;

	/* Ensure SPI ROM is in read mode */
	rtk129x_nor_sfc_read_mode(mtd);

	return 0;
}

static int rtk129x_nor_sfc_erase(struct mtd_info *mtd, struct erase_info *instr)
{
	struct udevice *dev = mtd->dev;
	struct rtk129x_nor_sfc_plat *plat = dev_get_plat(dev);
	struct rtk129x_nor_sfc_priv *priv = dev_get_priv(dev);
	struct rtk129x_nor_sfc_regs *regs = plat->regs;
	size_t erase_addr = instr->addr;
	size_t erase_len = instr->len;
	size_t erase_end = erase_addr + erase_len;
	size_t erase_chk_addr;
	size_t erase_chk_end;
	u32 erase_opcode;
	u32 erase_sector_size;
	u32 loop_cnt;
	volatile u8 tmp_sts;

	/* Check that requested erasure is within the ROM address range */
	if (erase_end > mtd->size) {
		dev_err(dev, "error, requested erasure too large!\n");
		return -EINVAL;
	}

	/* ToDo: Need to implement using the minimum required sector size */
	erase_sector_size = mtd->erasesize;
	/* Get lower aligned start/end addresses */
	erase_addr &= ~(erase_sector_size - 1);
	erase_end += (erase_sector_size - 1);
	erase_end &= ~(erase_sector_size - 1);

        /* Choose which sector erase command to use */
        if (erase_sector_size == 0x10000) {
		erase_opcode = 0x000000d8;
        } else if (erase_sector_size == 0x8000) {
		erase_opcode = 0x00000052;
	} else if (erase_sector_size == 0x1000) {
		erase_opcode = 0x00000020;
	} else {
		/* No supported sector erase size */
		dev_err(dev, "error, unsupported erase sector size: %u\n", erase_sector_size);
		return -EINVAL;
        }

	/* Disable auto-prog */
	__raw_writel(0x00000005, &regs->sfc_wait_wr);
	__raw_writel(0x00000006, &regs->sfc_en_wr);
	SFC_SYNC;

	//if (flash_verbose)
	//	printf("%s: erasing sectors:    start: 0x%08lx       end: 0x%08lx      sector size: 0x%08x	opcode: 0x%08x\n",
	//			__func__, erase_addr, erase_end, erase_sector_size, erase_opcode);

	instr->state = MTD_ERASING;
	while (erase_addr < erase_end) {
		if (ctrlc()) {
			/* Enable auto-prog */
			__raw_writel(0x00000106, &regs->sfc_en_wr);
			__raw_writel(0x00000105, &regs->sfc_wait_wr);
			SFC_SYNC;

			if (flash_verbose)
				putc('\n');
			instr->fail_addr = MTD_FAIL_ADDR_UNKNOWN;
			instr->state = MTD_ERASE_FAILED;
			return -EIO;
		}

		/* Check if sector needs to be erased */
		erase_chk_addr = (size_t) priv->sfcdata_base + erase_addr;
		erase_chk_end = erase_chk_addr + erase_sector_size;
		/* Check if sector is blank */
		while (erase_chk_addr < erase_chk_end) {
			if (__raw_readb(erase_chk_addr) != 0xffffffff)
				break;
			erase_chk_addr += 4;
		}
		if (erase_chk_addr < erase_chk_end) {
			/* Write enable */
			__raw_writel(0x00000006, &regs->sfc_opcode);
			__raw_writel(0x00000000, &regs->sfc_ctrl);
			SFC_SYNC;
			tmp_sts = __raw_readb(priv->sfcdata_base + ((uintptr_t) erase_addr));

			/* Erase sector */
			__raw_writel(erase_opcode, &regs->sfc_opcode);
			__raw_writel(0x00000008, &regs->sfc_ctrl);
			SFC_SYNC;
			tmp_sts = __raw_readb(priv->sfcdata_base + ((uintptr_t) erase_addr));

			/* Read status registers until write operation completed */
			loop_cnt = 0;
			do {
				if ( !(loop_cnt & 0x1FF) ) {
					loop_cnt = 0;
					printf("c");
					mdelay(100);
				}
				loop_cnt++;
				__raw_writel(0x00000005, &regs->sfc_opcode);
				__raw_writel(0x00000010, &regs->sfc_ctrl);
				SFC_SYNC;
				tmp_sts = __raw_readb(priv->sfcdata_base + ((uintptr_t) erase_addr));
			} while (tmp_sts & 0x1);

			if (flash_verbose)
				putc('.');
		} else {
			if (flash_verbose)
				putc(',');
		}

		erase_addr += erase_sector_size;
	}
	instr->state = MTD_ERASE_DONE;

	/* Enable auto-prog */
	__raw_writel(0x00000106, &regs->sfc_en_wr);
	__raw_writel(0x00000105, &regs->sfc_wait_wr);
	SFC_SYNC;

	/* Ensure SPI ROM is in read mode */
	rtk129x_nor_sfc_read_mode(mtd);

	return 0;
}

static void rtk129x_nor_sfc_sync(struct mtd_info *mtd)
{
}

static int rtk129x_nor_sfc_lock(struct mtd_info *mtd, loff_t ofs, uint64_t len)
{
	return 0;
}

static int rtk129x_nor_sfc_unlock(struct mtd_info *mtd, loff_t ofs, uint64_t len)
{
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
	SFC_SYNC;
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
	flash->sector_count	= flash_id_info->n_sectors;
	flash->flash_id		= *flash_id_info->id;
	flash->start[0]		= base;
	for (int i = 1; i < flash->sector_count; i++)
		flash->start[i] = flash->start[i - 1] + mtd->erasesize;
	gd->bd->bi_flashstart = base;

        /* Ensure SPI ROM is in read mode */
        rtk129x_nor_sfc_read_mode(mtd);

	return 0;
}

static int rtk129x_nor_sfc_of_to_plat(struct udevice *dev)
{
	struct rtk129x_nor_sfc_plat *plat = dev_get_plat(dev);
	struct rtk129x_nor_sfc_priv *priv = dev_get_priv(dev);
	struct rtk129x_nor_sfc_regs *regs = plat->regs;

	/* Enable debug */
	//flash_verbose = 1;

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
	__raw_writel(0x001A1307, &regs->sfc_ce);		// setup control edge
	mdelay(100);

	/* Disable write protect */
	__raw_writel(0x00000000, &regs->sfc_wp);

	/* Enable write status register */
	__raw_writel(0x00000050, &regs->sfc_opcode);
	__raw_writel(0x00000000, &regs->sfc_ctrl);
	SFC_SYNC;

	/* Write status register , no memory protection */
	__raw_writel(0x00000001, &regs->sfc_opcode);
	__raw_writel(0x00000010, &regs->sfc_ctrl);
	SFC_SYNC;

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
