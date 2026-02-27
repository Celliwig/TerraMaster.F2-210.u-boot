// SPDX-License-Identifier: GPL-2.0+
// (C) 2026 Celliwig <celliwig@nym.hush.com>
//

#ifndef _RTK_CHIP_H
#define _RTK_CHIP_H

enum rtd_chip_id {
	RTK1198_CPU_ID,
	RTK1294_CPU_ID,
	RTK1295_CPU_ID,
	RTK1296_CPU_ID,
	RTK1355_CPU_ID,
	RTK1395_CPU_ID,
	RTD1619_CPU_ID,
};

enum rtd_chip_revision {
	RTK_CHIPREV_A00,
	RTK_CHIPREV_A01,
	RTK_CHIPREV_B00,
	RTK_CHIPREV_B01,
};

#define RTK129x_CPU_MASK	0x00000003
#define RTK1296_CPU_MASK	0x00000800
#define RTK1198_CPU_MASK	0x000003FF
#define RTK1198_CPU_VAL		0x201
#define EFUSE_ADDR		(0x980171d8)
#define CHIP_INFO1		(0x98007028)
#define SB2_BASE_ADDR		0x9801A000
#define CHIP_REV		0x00000204


/* RTK129x SoC revisions */
#define RTD129x_CHIP_A00	(0x00000000)
#define RTD129x_CHIP_A01	(0x00010000)
#define RTD129x_CHIP_B00	(0x00020000)
#define RTD129x_CHIP_B01	(0x00030000)


/* Function definitions */
bool is_chip_rtk129x(enum rtd_chip_id chip_id);
bool is_chip_rtk139x(enum rtd_chip_id chip_id);
bool is_chip_rtk16xx(enum rtd_chip_id chip_id);
enum rtd_chip_id get_rtk_chip_id(void);
enum rtd_chip_revision get_rtk_chip_revision(void);

#endif
