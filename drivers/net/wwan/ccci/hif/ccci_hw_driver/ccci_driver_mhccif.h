/* SPDX-License-Identifier: GPL-2.0
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __MODEM_MHCCIFHW_H__
#define __MODEM_MHCCIFHW_H__

#include "ccci_driver.h"

struct mhccif_hw_info {
	void __iomem *ap_mhccif_base;
	void __iomem *md_mhccif_base;
};

void mhccif_driver_init(struct ccci_hw_ctrl *hw_ctrl);

bool mhccif_ep2rc_reg_read(struct mtk_pci_dev *mtk_dev, u32 *reg);
void mhccif_rc2ep_swint_trigger(struct mtk_pci_dev *mtk_dev, u32 channel);

#endif
