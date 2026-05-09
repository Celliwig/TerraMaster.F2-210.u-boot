/*
 * This file is subject to the terms and conditions of the GNU General Public
 * License.  See the file "COPYING" in the main directory of this archive
 * for more details.
 *
 * Copyright (C) 2026 Celliwig <celliwig@nym.hush.com>
 *
 * Realtek secondary CPU release code
 *
 * Based on:
 *    U-Boot: arch/arm/cpu/armv8/rtd1295/cpu.c
 *      Copyright (C) 2015 Realtek Semiconductor Corp, Tom Ting <tom_ting@realtek.com>
 *    Linux:  drivers/soc/realtek/rtd129x/rtd129x_cpu_wrapper.c
 *	Copyright (c) 2017 Realtek Semiconductor Corp, Chih-Feng Tai <james.tai@realtek.com>
 *
 */

#include <asm/io.h>
#include <asm-generic/sections.h>
#include <linux/delay.h>
#include <rtk/rtd1295_cpu.h>

#define CONFIG_RTK_SLAVE_CPU_BOOT
#define RTK_SLAVE_CPU_ENTRY		_start_secondary_cpus


#ifdef CONFIG_RTK_SLAVE_CPU_BOOT

static inline void rtk_sync(void)
{
	asm volatile("DMB SY" : : : "memory");
	__raw_writel(0x00000000, 0x9801A020);
	asm volatile("DMB SY" : : : "memory");
}

#ifdef CONFIG_TARGET_RTD1293
void rtk_slave_cpu_init(void)
{
	int count  = 0;
	u64 core1_sync_reg=0;

	printf("Starting slave CPUs at: 0x%08lx\n", (uintptr_t) RTK_SLAVE_CPU_ENTRY);
	/* Turn on SLAVE CPU */
	__raw_writel((uintptr_t) RTK_SLAVE_CPU_ENTRY, CPU_RELEASE_ADDR);	// Set default release ADDR to uboot relocated start text
	asm volatile ("ISB SY" : : : "memory");
	rtk_sync();

	__raw_writel(0x00010000, 0x9801D104);
	asm volatile ("ISB SY" : : : "memory");
	rtk_sync();

	__raw_writel(0x0333330C, 0x9801D530);
	asm volatile ("ISB SY" : : : "memory");
	rtk_sync();

	__raw_writel(0x011F3BFF, 0x9801D100);
	asm volatile ("ISB SY" : : : "memory");
	rtk_sync();

	__raw_writel(0x031F3BFF, 0x9801D100);
	asm volatile ("ISB SY" : : : "memory");
	rtk_sync();

	//< B00, use SYS_DUMMY1~3 to sync
	if ( get_rtd129x_cpu_revision() < RTD129x_CHIP_REVISION_B00 ){//< B00 use SYS_DUMMY1~3
		core1_sync_reg = 0x98000454;
	}
	else{
		 //after B00, core 123 jump to FSBL directly
		__raw_writel(0x00000000, CPU_RELEASE_ADDR);
		asm volatile ("ISB SY" : : : "memory");
		rtk_sync();
		return;
	}

	//wait slave cores enter wfe
	while(__raw_readl(core1_sync_reg) != 0x1){
		count++;
		//printf("sync1 = 0x%08x\n", __raw_readl(core1_sync_reg));
		//printf("sync2 = 0x%08x\n", __raw_readl(core2_sync_reg));
		//printf("sync3 = 0x%08x\n", __raw_readl(core3_sync_reg));
		if (count > 10000) break;
		udelay(100);
	}
	//clear flag
	__raw_writel(0x00000000, core1_sync_reg);
	asm volatile ("ISB SY" : : : "memory");
	rtk_sync();

	/* Release Slave CPUs From ROM code and enter WFI in uboot entry */
	asm volatile("sev" : : : "memory");

   	//wait slave cores get release address 0x21000
	count = 0;
	while(__raw_readl(core1_sync_reg) != 0x1){
		count++;
		//printf("sync1 = 0x%08x\n", __raw_readl(core1_sync_reg));
		//printf("sync2 = 0x%08x\n", __raw_readl(core2_sync_reg));
		//printf("sync3 = 0x%08x\n", __raw_readl(core3_sync_reg));
		if (count > 10000) break;
		udelay(100);
	}
	//clear flag
	__raw_writel(0x00000000, core1_sync_reg);
	asm volatile ("ISB SY" : : : "memory");
	rtk_sync();
	 // clear the CPU release addr so it will stay in wfe loop until kernel fill it with correct start addr
	__raw_writel(0x00000000, CPU_RELEASE_ADDR);
	asm volatile ("ISB SY" : : : "memory");
	rtk_sync();

}
#else
void rtk_slave_cpu_init(void)
{
	int count = 0;
	u32 tmp_reg;
	u64 core1_sync_reg=0, core2_sync_reg=0, core3_sync_reg=0;
	u64 scpu_addr_base = 0x9801d000;

	printf("Starting slave CPUs at: 0x%08lx\n", (uintptr_t) RTK_SLAVE_CPU_ENTRY);
	/* Turn on SLAVE CPU */
	__raw_writel((uintptr_t) RTK_SLAVE_CPU_ENTRY, CPU_RELEASE_ADDR);	// Set default release ADDR to uboot relocated start text
	asm volatile ("ISB SY" : : : "memory");
	rtk_sync();

	/*
	 * 1. Assert nCPUPORESET LOW.
	 * Ensure DBGPWRDUP is held LOW to prevent any external debug access to the core.
	 */
	tmp_reg = __raw_readl(scpu_addr_base + 0x100);
	tmp_reg &= ~(0xeUL << 24);
	tmp_reg &= ~(0xeUL << 4);
	tmp_reg &= ~(0xeUL << 0);
	__raw_writel(tmp_reg, scpu_addr_base + 0x100);
	asm volatile ("ISB SY" : : : "memory");
	rtk_sync();

	/*
	 * 2. Apply power to the PDCPU power domain.
	 * Keep the state of the signals nCPUPORESET and DBGPWRDUP LOW.
	 */
	tmp_reg = __raw_readl(scpu_addr_base + 0x530);
	tmp_reg |= 0xfUL << 8;
	__raw_writel(tmp_reg, scpu_addr_base + 0x530);
	asm volatile ("ISB SY" : : : "memory");
	rtk_sync();
	//mdelay(3);
	tmp_reg = __raw_readl(scpu_addr_base + 0x530);
	tmp_reg |= 0xfUL << 12;
	__raw_writel(tmp_reg, scpu_addr_base + 0x530);
	asm volatile ("ISB SY" : : : "memory");
	rtk_sync();

	tmp_reg = __raw_readl(scpu_addr_base + 0x534);
	if ((unlikely(tmp_reg & 0xf) > 0)) {
		//WARN_ON(1);
		pr_err("%s: L1 cache is in power-saving mode.\n", __func__);
		pr_err("%s: 0x9801D534 = %x\n",
			__func__,
			readl(scpu_addr_base + 0x534));
	}

	/* 3. Release the core output clamps */
	tmp_reg = __raw_readl(scpu_addr_base + 0x530);
	tmp_reg &= ~(0xfUL << 0);
	__raw_writel(tmp_reg, scpu_addr_base + 0x530);
	asm volatile ("ISB SY" : : : "memory");
	rtk_sync();

	/* 4. Dessert resets: nCOREPORESET, nCORERESET */
	tmp_reg = __raw_readl(scpu_addr_base + 0x100);
	tmp_reg |= 0xfUL << 0;
	tmp_reg |= 0xfUL << 4;
	__raw_writel(tmp_reg, scpu_addr_base + 0x100);
	asm volatile ("ISB SY" : : : "memory");
	rtk_sync();

	mdelay(500);

	/* 5. Wait for SMPEN to be set. */
	tmp_reg = __raw_readl(scpu_addr_base + 0x104);
	if (unlikely(((tmp_reg >> 16) & 0xf) != 0xf)) {
		//WARN_ON(1);
		pr_err("%s: Waiting for CPUs [0x%02x] SMPEN to be set\n", __func__, tmp_reg);
	}

	/*
	 * 6. Assert DBGPWRDUP HIGH to
	 * allow external debug access to the core.
	 */
	tmp_reg = __raw_readl(scpu_addr_base + 0x100);
	tmp_reg |= 0xfUL << 24;
	__raw_writel(tmp_reg, scpu_addr_base + 0x100);
	asm volatile ("ISB SY" : : : "memory");
	rtk_sync();


	// < B00, use SYS_DUMMY1~3 to sync
	if ( get_rtd129x_cpu_revision() < RTD129x_CHIP_REVISION_B00 ){			// < B00 use SYS_DUMMY1~3
		printf("Booting secondary CPUs with revision: <B00\n");
		core1_sync_reg = 0x98000454;
		core2_sync_reg = 0x98000458;
		core3_sync_reg = 0x9800045c;
	} else {
		printf("Booting secondary CPUs with revision: >=B00\n");
		// After B00, core 123 jump to FSBL directly
		// Don't clear CPU release address, primary CPU will reach here before secondary processors
		//__raw_writel(0x00000000, CPU_RELEASE_ADDR);
		asm volatile ("ISB SY" : : : "memory");
		rtk_sync();
		return;
	}

	// Wait slave cores enter wfe
	while (__raw_readl(core1_sync_reg) != 0x1 || __raw_readl(core2_sync_reg) != 0x2  || __raw_readl(core3_sync_reg) != 0x3) {
		count++;
		//printf("sync1 = 0x%08x\n", __raw_readl(core1_sync_reg));
		//printf("sync2 = 0x%08x\n", __raw_readl(core2_sync_reg));
		//printf("sync3 = 0x%08x\n", __raw_readl(core3_sync_reg));
		if (count > 10000) break;
		udelay(100);
	}
	// Clear flag
	__raw_writel(0x00000000, core1_sync_reg);
	__raw_writel(0x00000000, core2_sync_reg);
	__raw_writel(0x00000000, core3_sync_reg);
	asm volatile ("ISB SY" : : : "memory");
	rtk_sync();

	/* Release Slave CPUs From ROM code and enter WFI in uboot entry */
	asm volatile("sev" : : : "memory");

	// Wait slave cores get release address 0x21000
	count = 0;
	while(__raw_readl(core1_sync_reg) != 0x1 || __raw_readl(core2_sync_reg) != 0x2  || __raw_readl(core3_sync_reg) != 0x3){
		count++;
		//printf("sync1 = 0x%08x\n", __raw_readl(core1_sync_reg));
		//printf("sync2 = 0x%08x\n", __raw_readl(core2_sync_reg));
		//printf("sync3 = 0x%08x\n", __raw_readl(core3_sync_reg));
		if (count > 10000) break;
		udelay(100);
	}
	// Clear flag
	__raw_writel(0x00000000, core1_sync_reg);
	__raw_writel(0x00000000, core2_sync_reg);
	__raw_writel(0x00000000, core3_sync_reg);
	asm volatile ("ISB SY" : : : "memory");
	rtk_sync();
	// Clear the CPU release addr so it will stay in wfe loop until kernel fill it with correct start addr
	__raw_writel(0x00000000, CPU_RELEASE_ADDR);
	asm volatile ("ISB SY" : : : "memory");
	rtk_sync();

}
#endif

#endif //CONFIG_RTK_SLAVE_CPU_BOOT:
