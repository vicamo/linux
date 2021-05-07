/* SPDX-License-Identifier: GPL-2.0
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __MD_SYS1_PLATFORM_H__
#define __MD_SYS1_PLATFORM_H__

#include "modem_sys.h"

#define TOPRGU_BASE			(0x10007000)
#define TOPRGU_WDT_SWRST		(TOPRGU_BASE + 0x014)
#define TOPRGU_WDT_LATCH_CTL2		(TOPRGU_BASE + 0x048)
#define TOPRGU_CH_PCIE_IRQ_STA		(TOPRGU_BASE + 0x90C)

#define rgu_write32(b, a, v)		mt_reg_sync_writel(v, (b) + (a))
#define rgu_read32(b, a)		ioread32((void __iomem *)((b) + (a)))

struct md_sys1_info {
	unsigned int	exp_id;
	spinlock_t	exp_spinlock; /* Protect exp_id containing EX events */
	atomic_t	md_ex_irq_enabled;
	unsigned int	md_ex_irq_id;
};

int md_power_on(struct ccci_modem *md);
void md_mhccif_mask_set(struct ccci_modem *md, u32 bitmask, bool ismask);
int md_get_mdsys1_hw_info(struct mtk_pci_dev *mtk_dev,
			  struct ccci_dev_cfg *dev_cfg, struct ccci_modem *md);

int ccci_modem_syssuspend(void);
void ccci_modem_sysresume(void);
u32 ccci_dummy_register_val_get(struct ccci_modem *md, int n);
void ccci_dummy_register_val_write(struct ccci_modem *md, int n);

#endif /* __CLDMA_PLATFORM_H__ */
