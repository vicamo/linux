/* SPDX-License-Identifier: GPL-2.0
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __MODEM_CCCIDRV_H__
#define __MODEM_CCCIDRV_H__

#include "../../ccci_core/ccci_common.h"
#include "../../hif/ccci_hif.h"
#include "../../mtk_pci.h"

enum hw_direction {
	AP_TO_MD = 0,
	MD_TO_AP = 1,
	SAP_TO_EAP = 2,
};

enum hw_mode {
	MODE_BIT_32 = 0,
	MODE_BIT_36 = 1,
	MODE_BIT_40 = 2,
	MODE_BIT_64 = 3,
};

struct ccci_hw_ctrl;

struct irq_ops {
	void (*register_isr)(struct ccci_hw_ctrl *hw_ctrl, int(*)(void *), void *param);
	void (*enable_irqs)(struct ccci_hw_ctrl *hw_ctrl);
	void (*disable_irq)(struct ccci_hw_ctrl *hw_ctrl);
};

struct ccci_irq_hd {
	int (*usr_hd)(void *param);
	void *param;
};

struct ccci_hw_ctrl {
	u8 hif_id;
	struct device *dma_dev;
	struct mtk_pci_dev *mtk_dev;
	void *private;
	struct ccci_irq_hd irqhd;
	struct irq_ops irqops;
	struct ccci_hw_ops *opts;
};

struct cldma_hw_info *cldma_driver_init(struct ccci_hw_ctrl *hw_ctrl);

struct ccci_hw_ops {
	/* must-have */
	void (*ccci_hw_send)(struct ccci_hw_ctrl *hw_ctrl, unsigned char qno);
	unsigned int (*ccci_hw_rx_done)(struct ccci_hw_ctrl *hw_ctrl,
					unsigned int bitmask);
};

struct ccci_hw_ctrl *ccci_hw_ctrl_get_by_id(unsigned char md_id, unsigned char hif_id);
int ccci_hw_ctrl_set_by_id(unsigned char md_id, unsigned char hif_id, struct ccci_hw_ctrl *hw_ctrl);
void ccci_hw_send(struct ccci_hw_ctrl *hw_ctrl, unsigned char qno);
unsigned int ccci_hw_rx_done(struct ccci_hw_ctrl *hw_ctrl, unsigned int bitmask);
void ccci_driver_uninit(unsigned char md_id, unsigned char hif_id);

#endif
