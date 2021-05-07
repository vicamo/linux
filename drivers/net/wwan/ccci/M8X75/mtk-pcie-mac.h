/* SPDX-License-Identifier: GPL-2.0
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __MTK_PCIE_MAC_H__
#define __MTK_PCIE_MAC_H__

#include "PCIE_MAC_IREG_c_header.h"

#define ATR_PORT_OFFSET		0x100
#define ATR_TABLE_OFFSET	0x20
#define ATR_TABLE_NUM_PER_ATR	8

#define OPERATION_GET		0
#define OPERATION_CLEAR		1
/* Interrupt offset for ext interrupt */
#define PCIE_EXT_INTERRUPT_OFFSET	24

#define mtk_pcie_ext_int_status_clear(pbase, intr) \
	REG_SET(MTK_ISTAT_HST(pbase), \
	(1 << (PCIE_EXT_INTERRUPT_OFFSET + (intr))))
#define mtk_pcie_set_msix_mask(pbase, ext_id)	\
	REG_SET(MTK_IMASK_HOST_MSIX_CLR_GRP0_0(pbase), 1 << (ext_id))
#define mtk_pcie_ext_int_status_clear_msix(pbase, intr) \
	REG_SET(MTK_MSIX_ISTAT_HST_GRP0_0(pbase), \
	(1 << (PCIE_EXT_INTERRUPT_OFFSET + (intr))))

struct mtk_addr_base {
	PPCIE_MAC_IREG_REGS pcie_mac_ireg_base;  /* PCIE MAC register base */
	u64 pcie_ext_reg_base; /* ext reg base */
	u64 pcie_ext_mem_base; /* pcie mem base */
	u64 pcie_dev_reg_trsl_addr;
	u64 infracfg_ao_dev;  /* device view infra ao base */
	u64 infracfg_ao_base; /* host view infra ao base */
	u64 mhccif_rc_base;   /* host view of mhccif rc base addr  */
	u64 mhccif_ep_base;   /* host view of mhccif ep base addr */
};

enum atr_type {
	ATR_PCI2AXI = 0,
	ATR_AXI2PCI
};

enum atr_src_port {
	ATR_SRC_PCI_WIN0 = 0,
	ATR_SRC_PCI_WIN1,
	ATR_SRC_AXIS_0,
	ATR_SRC_AXIS_1,
	ATR_SRC_AXIS_2,
	ATR_SRC_AXIS_3,
};

enum atr_dst_port {
	ATR_DST_PCI_TRX = 0,
	ATR_DST_PCI_CONFIG,
	ATR_DST_AXIM_0 = 4,
	ATR_DST_AXIM_1,
	ATR_DST_AXIM_2,
	ATR_DST_AXIM_3,
};

struct mtk_atr_config {
	u64 src_addr;
	u64 trsl_addr;
	u64 size;
	enum atr_type type;	//Port type
	u32 port;	//Port number
	u32 table;	//Table number(8 tables for each port)
	enum atr_dst_port trsl_id;
	u32 trsf_param;
	u32 transparent;
};

inline void mtk_pcie_intr_enable(PPCIE_MAC_IREG_REGS pbase, bool enable);
int mtk_pcie_atr_init(struct pci_dev *dev);
void mtk_pci_mac_msix_desc_mask_irq(struct pci_dev *dev, u32 entry_nr, u32 flag);
void mtk_pcie_set_int_mask(struct mtk_pci_dev *mtk_dev,
			   enum pcie_int intr_type, bool mask);
bool mtk_pcie_int_judge(PPCIE_MAC_IREG_REGS pbase, u32 *ret_status);
int mtk_pcie_control_atr_event(struct mtk_pci_dev *mtk_dev,
			       enum pcie_int atr_type, u32 operation);
void mtk_pcie_set_host_int_en_mask(PPCIE_MAC_IREG_REGS pbase, u32 mask);
inline unsigned int mtk_pcie_msix_status_get(PPCIE_MAC_IREG_REGS pbase);
void mtk_pcie_msix_ctrl_cfg(PPCIE_MAC_IREG_REGS pbase, int msix_count);
int mtk_pcie_msix_irq_raw_status(PPCIE_MAC_IREG_REGS pbase, int irqno);

#endif /*__MTK_PCIE_MAC_H__*/
