// SPDX-License-Identifier: GPL-2.0+
// (C) 2026 Celliwig <celliwig@nym.hush.com>
//

#include <asm/io.h>
#include <rtk/rtk_chip.h>


bool is_chip_rtk129x(enum rtd_chip_id chip_id) {
	switch (chip_id) {
	case RTK1294_CPU_ID:
	case RTK1295_CPU_ID:
	case RTK1296_CPU_ID:
		return true;
	default:
		return false;
	}
}


bool is_chip_rtk139x(enum rtd_chip_id chip_id) {
	switch (chip_id) {
	case RTK1355_CPU_ID:
	case RTK1395_CPU_ID:
		return true;
	default:
		return false;
	}
}


bool is_chip_rtk16xx(enum rtd_chip_id chip_id) {
	switch (chip_id) {
	case RTD1619_CPU_ID:
		return true;
	default:
		return false;
	}
}


/* RTK129x support */
#if CONFIG_IS_ENABLED(SOC_RTK129X)

enum rtd_chip_id get_rtk_chip_id(void) {
	int cpu_id = RTK1295_CPU_ID;

	if ((readl((volatile u32*)(EFUSE_ADDR)) & RTK129x_CPU_MASK) == RTK1294_CPU_ID) {
		cpu_id = RTK1294_CPU_ID;
	} else if ((readl((volatile u32*)(CHIP_INFO1)) & RTK1296_CPU_MASK)) {
		cpu_id = RTK1296_CPU_ID;
	} else if ((readl((volatile u32*)(CHIP_INFO1)) & RTK1198_CPU_MASK) == RTK1198_CPU_VAL) {
		cpu_id = RTK1198_CPU_ID;
	}

	return cpu_id;
}


enum rtd_chip_revision get_rtk_chip_revision(void) {
	int val = readl(SB2_BASE_ADDR + CHIP_REV);

	switch (val) {
	case (RTD129x_CHIP_A00):
		return RTK_CHIPREV_A00;
	case (RTD129x_CHIP_A01):
		return RTK_CHIPREV_A01;
	case (RTD129x_CHIP_B00):
		return RTK_CHIPREV_B00;
	case (RTD129x_CHIP_B01):
		return RTK_CHIPREV_B01;
	default:
		printk("%s: Not define chip revision 0x%x\n", __func__, val);
	}
	return 0;
}

#endif
