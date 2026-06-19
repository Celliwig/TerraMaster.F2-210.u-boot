/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * Copyright (c) 2017 Tuomas Tynkkynen
 */

#ifndef __CONFIG_H
#define __CONFIG_H

/* Physical memory map */
#define CFG_SYS_SDRAM_BASE		0x00000000

/* Secondary CPUs watch this address to look for a jump address */
#define RTD1295_CPU_RELEASE_ADDR	0x9801aa44
#define RTD1395_CPU_RELEASE_ADDR	0x98007f30
#define RTD161X_CPU_RELEASE_ADDR	0x98007f30
#define CPU_RELEASE_ADDR		RTD1295_CPU_RELEASE_ADDR

/* GIC-400 setting */
#define GICD_BASE			0xff011000
#define GICC_BASE			0xff012000

/* Include SPI flash ROM IDs */
#define CONFIG_SPI_FLASH_WINBOND

#endif /* __CONFIG_H */
