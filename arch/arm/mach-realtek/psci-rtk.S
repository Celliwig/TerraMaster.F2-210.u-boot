// SPDX-License-Identifier: GPL-2.0
/*
 * This file implements basic PSCI support for Realtek
 *
 * Copyright (C) 2026 Celliwig <celliwig@nym.hush.com>
 *
 * Based on psci-rcar64.c
 */

#include <config.h>
#include <linux/linkage.h>
#include <asm/psci.h>

/* Watchdog register definitions */
#define RTK_WDT_REG_BASE		0x98007680
#define RTK_WDT_REG_CTL			0x00
#define RTK_WDT_REG_CNTR_RST		0x04
#define RTK_WDT_REG_NMI			0x08
#define RTK_WDT_REG_OVERFLOW		0x0C
#define RTK_WDT_REG_RSTB_CNT		0x40
#define RTK_WDT_CMD_RESET		0x01
#define RTK_WDT_CMD_START		0xFF
#define RTK_WDT_CMD_STOP		0xA5


	.pushsection ._secure.text, "ax"

/* PSCI function: Version */
.globl	psci_version
psci_version:
	ldr	w0, =ARM_PSCI_VER_1_1			/* PSCI v1.1 */
	ret


/* PSCI function: Features */
.globl  psci_features
psci_features:
	ldr	x2, =ARM_PSCI_0_2_FN_PSCI_VERSION
	cmp	x1, x2
	beq	1f
	ldr	x2, =ARM_PSCI_0_2_FN_SYSTEM_RESET
	cmp	x1, x2
	beq	1f
	ldr	x2, =ARM_PSCI_1_1_FN64_SYSTEM_RESET2
	cmp	x1, x2
	beq	1f
	ldr	x2, =ARM_PSCI_0_2_FN_SYSTEM_OFF
	cmp	x1, x2
	beq	1f

	ldr	x0, =ARM_PSCI_RET_NI			/* Feature doesn't exist */
	ret
1:
	movz	x0, #0x0				/* Feature exists */
	ret


/* PSCI function: System Reset 2 */
.globl  psci_system_reset2_64
psci_system_reset2_64:

/* PSCI function: System Reset */
.globl  psci_system_reset
psci_system_reset:
	/* Set reset reason */
	movz	x2, #0x9800, lsl #16
	movk	x2, #0x7640
	movz	w3, #0xAABB, lsl #16
	movk	w3, #0xCC00
	str	w3, [x2]

	/* Update Watchdog OE */
	movz	x2, #0x9800, lsl #16
	movk	x2, #0x76C4
	movz	w3, #0x0
	str	w3, [x2]

/* PSCI function: System Power Off */
.globl  psci_system_off
psci_system_off:
	/* Trigger watchdog reset */
	movz	x2, #0x9800, lsl #16
	movk	x2, #0x7680
	movz	w3, #RTK_WDT_CMD_STOP
	str	w3, [x2]				/* Watchdog: stop */
	movz	w3, #RTK_WDT_CMD_RESET
	str	w3, [x2, #RTK_WDT_REG_CNTR_RST]		/* Watchdog: reset */
	movz	w3, #0x01
	str	w3, [x2, #RTK_WDT_REG_OVERFLOW]		/* Watchdog: set overflow value */
	movz	w3, #RTK_WDT_CMD_START
	str	w3, [x2]				/* Watchdog: start */

1:      wfi
        b       1b


	.popsection
