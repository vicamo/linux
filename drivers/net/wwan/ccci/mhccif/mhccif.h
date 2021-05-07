/* SPDX-License-Identifier: GPL-2.0
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __MHCCIF_H__
#define __MHCCIF_H__

#include "mhccif_reg.h"

#define MHCCIF_INT_CH_NUMBER (32)

/* MHCCIF Channel Number, Host to Device */
#define MHCCIF_H2D_INT_EXCEPT_ACK		(1)
#define MHCCIF_H2D_INT_EXCEPT_CLEARQ_ACK	(2)
#define MHCCIF_H2D_INT_PCIE_DS_LOCK		(3) /* PCIE PM */
#define MHCCIF_H2D_RESERVED_FOR_CLDMA0		(4)
#define MHCCIF_H2D_RESERVED_FOR_CLDMA1		(5)
#define MHCCIF_H2D_RESERVED_FOR_CLDMA3		(6)
#define MHCCIF_H2D_RESERVED_FOR_CLDMA2		(7)
#define MHCCIF_H2D_RESERVED_FOR_DPMAIF		(8)
#define MHCCIF_H2D_INT_PCIE_PM_SUSPEND_REQ	(9)
#define MHCCIF_H2D_INT_PCIE_PM_RESUME_REQ	(10)
#define MHCCIF_H2D_INT_PCIE_PM_SUSPEND_REQ_AP	(11)
#define MHCCIF_H2D_INT_PCIE_PM_RESUME_REQ_AP	(12)
#define MHCCIF_H2D_INT_DEVICE_RESET		(13)

/* MHCCIF Channel Number, Device to Host */
#define MHCCIF_D2H_INT_PCIE_DS_LOCK_ACK		(0)
#define MHCCIF_D2H_INT_EXCEPT_INIT		(1)
#define MHCCIF_D2H_INT_EXCEPT_INIT_DONE		(2)
#define MHCCIF_D2H_INT_EXCEPT_CLEARQ_DONE	(3)
#define MHCCIF_D2H_INT_EXCEPT_ALLQ_RESET	(4)
#define MHCCIF_BOOT_FLOW_SYNC			(5)
/* PCIE/PM */
#define MHCCIF_D2H_RESERVED_FOR_CLDMA0		(6)
#define MHCCIF_D2H_RESERVED_FOR_CLDMA1		(7)
#define MHCCIF_D2H_RESERVED_FOR_CLDMA3		(8)
#define MHCCIF_D2H_RESERVED_FOR_CLDMA0_2	(9)
#define MHCCIF_D2H_RESERVED_FOR_DPMAIF		(10)
#define MHCCIF_D2H_INT_PCIE_PM_SUSPEND_ACK	(11)
#define MHCCIF_D2H_INT_PCIE_PM_RESUME_ACK	(12)
#define MHCCIF_D2H_INT_PCIE_PM_SUSPEND_ACK_AP	(13)
#define MHCCIF_D2H_INT_PCIE_PM_RESUME_ACK_AP	(14)
#define MHCCIF_D2H_INT_ASYNC_HS_NOTIFY_SAP	(15)
#define MHCCIF_D2H_INT_ASYNC_HS_NOTIFY_MD	(16)

/* MHCCIF Spare Register Number, Host to Device */
#define MHCCIF_H2D_REG_PCIE_PM_MSG		(1)
#define MHCCIF_H2D_REG_PCIE_PM_MSG_AP		(2)

/* MHCCIF Spare Register Number, Device to Host */
#define MHCCIF_D2H_REG_PCIE_PM_MSG		(1)
#define MHCCIF_D2H_REG_PCIE_PM_MSG_AP		(2)

#define H2D_INT_CCCI_EXP_ACK(n)	RC2EP_SW_SET_BSY_N(n)

void mhccif_mask_set(struct mtk_pci_dev *mtk_dev, u32 val);
void mhccif_mask_clr(struct mtk_pci_dev *mtk_dev, u32 val);
int mhccif_init(void *param);
int mhccif_deinit(void *param);
void mtk_pcie_clear_mhccif_int(struct mtk_pci_dev *mtk_dev, u32 reg);
bool mhccif_ep2rc_reg_read(struct mtk_pci_dev *mtk_dev, u32 *reg);
void mhccif_rc2ep_swint_trigger(struct mtk_pci_dev *mtk_dev, u32 channel);
void __mhccif_rc2ep_swint_trigger(struct mtk_pci_dev *mtk_dev, u32 channel);

#endif /*__MHCCIF_H__*/
