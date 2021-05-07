// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#include <linux/io.h>
#include <linux/msi.h>
#include <linux/pci.h>

#include "mtk-pci.h"
#include "mtk-pcie-mac.h"
#include "mtk-pcie.h"
#include "mtk-atr.h"
#include "mtk_util_log.h"

#define TAG	("PCIE")

static void mtk_disable_atr_table(PPCIE_MAC_IREG_REGS pbase,
				  enum atr_src_port port, u32 table)
{
	u8 *reg;
	u32 val;
	int offset;

	MTK_DEBUG_LOG(TAG, "Disable ATR port %d table %d:\n", port, table);

	/* Calculate table offset */
	offset = (ATR_PORT_OFFSET * port) + (ATR_TABLE_OFFSET * table);

	/* Disable table by SRC_ADDR_L */
	reg = (u8 *)(MTK_REG_BASE_ATR_PCIE_WIN0_T0_ATR_PARAM_SRC_ADDR_LSB(pbase)) +
		offset;
	val = 0x0;
	REG_IO_WRITE32(reg, val);

	/* Flush the disable ATR operation */
	mb();
}

static void mtk_disable_all_atr_table(PPCIE_MAC_IREG_REGS pbase, enum atr_src_port port)
{
	int i;

	for (i = 0; i < ATR_TABLE_NUM_PER_ATR; i++)
		mtk_disable_atr_table(pbase, port, i);
}

static int mtk_setup_atr(PPCIE_MAC_IREG_REGS pbase, struct mtk_atr_config *cfg)
{
	u8 *reg;
	u32 val, size_h, size_l;
	int atr_size;
	int pos = 0, offset;

	if (cfg->transparent) {
		/* No address conversion is performed */
		atr_size = 0x3F;
	} else {
		size_l = cfg->size & 0xFFFFFFFF;
		size_h = cfg->size >> 32;
		pos = ffs(size_l);
		if (pos) {
			atr_size = pos - 1 - 1;
		} else {
			pos = ffs(size_h);
			atr_size = pos + 32 - 1 - 1;
		}

		if (cfg->src_addr & (cfg->size - 1)) {
			MTK_ERR_LOG(TAG,
				    "[%s]Src addr is not aligned to size\n",
				    __FILE__);
			return -1;
		}

		if (cfg->trsl_addr & (cfg->size - 1)) {
			MTK_ERR_LOG(TAG,
				    "[%s]Trsl addr %llx not aligned to size %llx\n",
				    __FILE__, cfg->trsl_addr, cfg->size - 1);
			return -1;
		}
	}

	MTK_INFO_LOG(TAG, "Set up ATR:\n");
	MTK_INFO_LOG(TAG, "src addr 0x%0lx, trsl addr 0x%0lx\n",
		     (unsigned long)cfg->src_addr, (unsigned long)cfg->trsl_addr);
	MTK_INFO_LOG(TAG, "size 0x%0lx, port type %d, port num %d\n",
		     (unsigned long)cfg->size, cfg->type, cfg->port);
	MTK_INFO_LOG(TAG,
		     "table %d, trsl id %d, trsf param 0x%x, transparent 0x%x\n",
		     cfg->table, cfg->trsl_id, cfg->trsf_param, cfg->transparent);
	MTK_INFO_LOG(TAG, "pos %d, atr_size %d\n",
		     pos, atr_size);

	/* Calculate table offset */
	offset = (ATR_PORT_OFFSET * cfg->port) +
		(ATR_TABLE_OFFSET * cfg->table);

	/* SRC_ADDR_H */
	reg = (u8 *)MTK_REG_BASE_ATR_PCIE_WIN0_T0_SRC_ADDR_MSB(pbase) + offset;
	val = (u32)(cfg->src_addr >> 32);
	REG_IO_WRITE32(reg, val);

	/* TRSL_ADDR_L */
	reg = (u8 *)MTK_REG_BASE_ATR_PCIE_WIN0_T0_TRSL_ADDR_LSB(pbase) + offset;
	val = (u32)(cfg->trsl_addr & 0xFFFFF000);
	REG_IO_WRITE32(reg, val);

	/* TRSL_ADDR_H */
	reg = (u8 *)MTK_REG_BASE_ATR_PCIE_WIN0_T0_TRSL_ADDR_MSB(pbase) + offset;
	val = (u32)(cfg->trsl_addr >> 32);
	REG_IO_WRITE32(reg, val);

	/* TRSL_PARAM */
	reg = (u8 *)MTK_REG_BASE_ATR_PCIE_WIN0_T0_TRSL_PARAM(pbase) + offset;
	val = (cfg->trsf_param << 16) | cfg->trsl_id;
	REG_IO_WRITE32(reg, val);

	/* SRC_ADDR_L */
	reg = (u8 *)MTK_REG_BASE_ATR_PCIE_WIN0_T0_ATR_PARAM_SRC_ADDR_LSB(pbase)
		+ offset;
	val = (u32)(cfg->src_addr & 0xFFFFF000) | (atr_size << 1) | 0x1;
	REG_IO_WRITE32(reg, val);

	/* Read back to ensure ATR is set */
	val = REG_IO_READ32(reg);

	/* Flush the ATR configuration.
	 * After this, MMIO of BAR2/3 would be used by upper layer
	 */
	mb();

	return 0;
}

static void mtk_pcie_set_dev_reg_trsl_addr(struct mtk_pci_dev *mtk_dev, u64 addr)
{
	mtk_dev->base_addr.pcie_dev_reg_trsl_addr = addr;
}

int mtk_pcie_atr_init(struct pci_dev *dev)
{
	struct mtk_pci_dev *mtk_dev;
	struct mtk_atr_config cfg;
	u32 i;

	MTK_INFO_LOG(TAG, "Init ATR tables\n");

	mtk_dev = pci_get_drvdata(dev);

	/* Disable all ATR table for all ports */
	for (i = ATR_SRC_PCI_WIN0; i <= ATR_SRC_AXIS_3 ; i++)
		mtk_disable_all_atr_table(mtk_dev->base_addr.pcie_mac_ireg_base,
					  i);

	/* Config ATR for RC to access device's register */
	MTK_INFO_LOG(TAG, "Setup BAR %d reg ATR\n", PCIE_REG_BAR);
	cfg.src_addr = mtk_dev->resource_start[PCIE_REG_BAR];
	cfg.size = PCIE_REG_SIZE;
	cfg.trsl_addr = PCIE_REG_TRSL_ADDR;
	cfg.type = ATR_PCI2AXI;
	cfg.port = PCIE_REG_PORT;
	cfg.table = PCIE_REG_TABLE_NUM;
	cfg.trsl_id = PCIE_REG_TRSL_PORT;
	cfg.trsf_param = 0x0;
	cfg.transparent = 0x0;
	mtk_disable_all_atr_table(mtk_dev->base_addr.pcie_mac_ireg_base,
				  cfg.port);
	mtk_setup_atr(mtk_dev->base_addr.pcie_mac_ireg_base, &cfg);

	/* Update translation base */
	mtk_pcie_set_dev_reg_trsl_addr(mtk_dev, PCIE_REG_TRSL_ADDR);

	/* Config ATR for EP to access RC's memory */
	for (i = PCIE_DEV_DMA_PORT_START; i <= PCIE_DEV_DMA_PORT_END; i++) {
		MTK_INFO_LOG(TAG, "Setup port %d dev dma ATR\n", i);
		cfg.src_addr = PCIE_DEV_DMA_SRC_ADDR;
		cfg.size = PCIE_DEV_DMA_SIZE;
		cfg.trsl_addr = PCIE_DEV_DMA_TRSL_ADDR;
		cfg.type = ATR_AXI2PCI;
		cfg.port = i;
		cfg.table = PCIE_DEV_DMA_TABLE_NUM;
		cfg.trsl_id = ATR_DST_PCI_TRX;
		cfg.trsf_param = 0x0;
		/* Enable transparent translation */
		cfg.transparent = PCIE_DEV_DMA_TRANSPARENT;
		mtk_disable_all_atr_table(mtk_dev->base_addr.pcie_mac_ireg_base,
					  cfg.port);
		mtk_setup_atr(mtk_dev->base_addr.pcie_mac_ireg_base, &cfg);
	}

	return 0;
}

inline void mtk_pcie_intr_enable(PPCIE_MAC_IREG_REGS pbase, bool enable)
{
	if (enable)
		ISTAT_HST_CTRL_SET_ISTAT_HST_DIS(MTK_ISTAT_HST_CTRL(pbase), 0x0);
	else
		ISTAT_HST_CTRL_SET_ISTAT_HST_DIS(MTK_ISTAT_HST_CTRL(pbase), 0x1);
}

bool mtk_pcie_int_judge(PPCIE_MAC_IREG_REGS pbase, u32 *ret_status)
{
	union istat_hst status;
	union int_en_hst int_en;

	status = (union istat_hst)MTK_ISTAT_HST(pbase);
	int_en = (union int_en_hst)MTK_INT_EN_HST(pbase);

	/* Check if the interrupt is shared with other device */
	if (unlikely(!status.raw))
		return false;

	*ret_status = 0;

	/* SAP RGU interrupt */
	if (unlikely(status.bits.SAP_RGU_INT & int_en.bits.SAP_RGU_INT_EN)) {
		MTK_DEBUG_LOG(TAG, "SAP RGU interrupt triggered(0x%x, 0x%x)\n",
			      status.bits.SAP_RGU_INT, int_en.bits.SAP_RGU_INT_EN);
		*ret_status |= 1 << SAP_RGU_INT;
	}

	/* SW interrupt */
	if (unlikely(status.bits.MHCCIF_INT & int_en.bits.MHCCIF_INT_EN)) {
		MTK_DEBUG_LOG(TAG, "MHCCIF interrupt triggered(0x%x, 0x%x)\n",
			      status.bits.MHCCIF_INT, int_en.bits.MHCCIF_INT_EN);
		*ret_status |= 1 << MHCCIF_INT;
	}

	/* CLDMA2 interrupt */
	if (unlikely(status.bits.CLDMA2_INT & int_en.bits.CLDMA2_INT_EN)) {
		MTK_DEBUG_LOG(TAG, "CLDMA2 interrupt triggered(0x%x, 0x%x)\n",
			      status.bits.CLDMA2_INT, int_en.bits.CLDMA2_INT_EN);
		*ret_status |= 1 << CLDMA2_INT;
	}

	/* CLDMA1 interrupt */
	if (unlikely(status.bits.CLDMA1_INT & int_en.bits.CLDMA1_INT_EN)) {
		MTK_DEBUG_LOG(TAG, "CLDMA1 interrupt triggered(0x%x, 0x%x)\n",
			      status.bits.CLDMA1_INT, int_en.bits.CLDMA1_INT_EN);
		*ret_status |= 1 << CLDMA1_INT;
	}

	/* CLDMA0 interrupt */
	if (unlikely(status.bits.CLDMA0_INT & int_en.bits.CLDMA0_INT_EN)) {
		MTK_DEBUG_LOG(TAG, "CLDMA0 interrupt triggered(0x%x, 0x%x)\n",
			      status.bits.CLDMA0_INT, int_en.bits.CLDMA0_INT_EN);
		*ret_status |= 1 << CLDMA0_INT;
	}

	/* DPMAIF interrupt */
	if (likely(status.bits.DPMAIF_INT & int_en.bits.DPMAIF_INT_EN)) {
		MTK_DEBUG_LOG(TAG, "DPMAIF interrupt triggered(0x%x, 0x%x)\n",
			      status.bits.DPMAIF_INT, int_en.bits.DPMAIF_INT_EN);
		*ret_status |= 1 << DPMAIF_INT;
	}

	/* CLDMA3 interrupt */
	if (unlikely(status.bits.CLDMA3_INT & int_en.bits.CLDMA3_INT_EN)) {
		MTK_DEBUG_LOG(TAG, "CLDMA0 interrupt triggered(0x%x, 0x%x)\n",
			      status.bits.CLDMA3_INT, int_en.bits.CLDMA3_INT_EN);
		*ret_status |= 1 << CLDMA3_INT;
	}

	/* DPMAIF2 interrupt */
	if (likely(status.bits.DPMAIF2_INT & int_en.bits.DPMAIF2_INT_EN)) {
		MTK_DEBUG_LOG(TAG, "DPMAIF2 interrupt triggered(0x%x, 0x%x)\n",
			      status.bits.DPMAIF2_INT, int_en.bits.DPMAIF2_INT_EN);
		*ret_status |= 1 << DPMAIF2_INT;
	}

	/* A_ATR_EVT interrupt */
	if (unlikely(status.bits.A_ATR_EVT & int_en.bits.A_ATR_EVT_EN)) {
		MTK_DEBUG_LOG(TAG,
			      "PCIE A_ATR_EVT interrupt triggered(0x%x, 0x%x)\n",
			      status.bits.A_ATR_EVT, int_en.bits.A_ATR_EVT_EN);
		*ret_status |= 1 << A_ATR_INT;	//FIXME: PCI2AXI==A_ATR?
	}
	/* P_ATR_EVT interrupt */
	if (unlikely(status.bits.P_ATR_EVT & int_en.bits.P_ATR_EVT_EN)) {
		MTK_DEBUG_LOG(TAG,
			      "PCIE P_ATR_EVT interrupt triggered(0x%x, 0x%x)\n",
			      status.bits.P_ATR_EVT, int_en.bits.P_ATR_EVT_EN);
		*ret_status |= 1 << P_ATR_INT;
	}
	return true;
}

void mtk_pci_mac_msix_desc_mask_irq(struct pci_dev *dev, u32 entry_nr, u32 flag)
{
	struct msi_desc *desc;
	u32 mask_bits;
	unsigned int offset = entry_nr * PCI_MSIX_ENTRY_SIZE +
						PCI_MSIX_ENTRY_VECTOR_CTRL;

	desc = first_pci_msi_entry(dev);
	mask_bits = readl(desc->mask_base + offset);

	mask_bits &= ~PCI_MSIX_ENTRY_CTRL_MASKBIT;
	if (flag)
		mask_bits |= PCI_MSIX_ENTRY_CTRL_MASKBIT;
	writel(mask_bits, desc->mask_base + offset);
}

static void mtk_pcie_set_int_mask_msix(struct mtk_pci_dev *mtk_dev,
				       enum pcie_int intr_type, bool mask)
{
	PPCIE_MAC_IREG_REGS base;

	if (unlikely(intr_type > END_INT)) {
		MTK_ERR_LOG(TAG,
			    "intr_type %d did not exist while setting int mask %d\n",
			    intr_type, mask);
		return;
	}
	base = mtk_dev->base_addr.pcie_mac_ireg_base;
	if (mask) {
		if (likely(intr_type <= END_EXT_INT))
			REG_SET(MTK_IMASK_HOST_MSIX_CLR_GRP0_0(base),
				(1 << (PCIE_EXT_INTERRUPT_OFFSET + intr_type)));
		else if (intr_type == A_ATR_INT)
			REG_SET(MTK_IMASK_HOST_MSIX_CLR_GRP0_0(base),
				REG_FLD_MSK(ISTAT_HST_FLD_A_ATR_EVT));
		else if (intr_type == P_ATR_INT)
			REG_SET(MTK_IMASK_HOST_MSIX_CLR_GRP0_0(base),
				REG_FLD_MSK(ISTAT_HST_FLD_P_ATR_EVT));
	} else {
		if (likely(intr_type <= END_EXT_INT))
			REG_SET(MTK_IMASK_HOST_MSIX_SET_GRP0_0(base),
				(1 << (PCIE_EXT_INTERRUPT_OFFSET + intr_type)));
		else if (intr_type == A_ATR_INT)
			REG_SET(MTK_IMASK_HOST_MSIX_SET_GRP0_0(base),
				REG_FLD_MSK(ISTAT_HST_FLD_A_ATR_EVT));
		else if (intr_type == P_ATR_INT)
			REG_SET(MTK_IMASK_HOST_MSIX_SET_GRP0_0(base),
				REG_FLD_MSK(ISTAT_HST_FLD_P_ATR_EVT));
	}
}

static int mtk_pcie_control_atr_event_msix(struct mtk_pci_dev *mtk_dev,
					   enum pcie_int atr_type, u32 operation)
{
	PPCIE_MAC_IREG_REGS base;

	if (atr_type < A_ATR_INT || atr_type > P_ATR_INT) {
		MTK_ERR_LOG(TAG, "atr_type %d does not exist\n",
			    atr_type);
		return 0;
	}

	base = mtk_dev->base_addr.pcie_mac_ireg_base;
	if (operation == OPERATION_GET) {
		if (atr_type == A_ATR_INT)
			return REG_FLD_GET(ISTAT_HST_FLD_A_ATR_EVT,
					   MTK_MSIX_ISTAT_HST_GRP0_0(base));
		else if (atr_type == P_ATR_INT)
			return REG_FLD_GET(ISTAT_HST_FLD_P_ATR_EVT,
					   MTK_MSIX_ISTAT_HST_GRP0_0(base));
	} else if (operation == OPERATION_CLEAR) {
		if (atr_type == A_ATR_INT)
			REG_SET(MTK_MSIX_ISTAT_HST_GRP0_0(base),
				REG_FLD_MSK(ISTAT_HST_FLD_A_ATR_EVT));
		else if (atr_type == P_ATR_INT)
			REG_SET(MTK_MSIX_ISTAT_HST_GRP0_0(base),
				REG_FLD_MSK(ISTAT_HST_FLD_P_ATR_EVT));
	} else {
		MTK_ERR_LOG(TAG, "Wrong operation:%d does not exist!\r\n", operation);
	}
	return 0;
}

void mtk_pcie_set_int_mask(struct mtk_pci_dev *mtk_dev, enum pcie_int intr_type, bool mask)
{
	PPCIE_MAC_IREG_REGS base;

	if (unlikely(intr_type > END_INT)) {
		MTK_ERR_LOG(TAG,
			    "intr_type %d does not exist while setting int mask %d\n",
			    intr_type, mask);

		return;
	}

	if (mtk_dev->pdev->msix_enabled)
		return mtk_pcie_set_int_mask_msix(mtk_dev, intr_type,  mask);

	base = mtk_dev->base_addr.pcie_mac_ireg_base;
	if (mask) {
		/* TRUE means MASK/disable interrupt !!!*/
		if (likely(intr_type <= END_EXT_INT))
			INT_EN_HST_CLR_SET_HST_INT_EN_CLR(MTK_INT_EN_HST_CLR(base),
							  (1 <<
							   (PCIE_EXT_INTERRUPT_OFFSET +
							    intr_type)));
		else if (intr_type == A_ATR_INT)
			INT_EN_HST_CLR_SET_HST_INT_EN_CLR(MTK_INT_EN_HST_CLR(base),
							  REG_FLD_MSK(ISTAT_HST_FLD_A_ATR_EVT));
		else if (intr_type == P_ATR_INT)
			INT_EN_HST_CLR_SET_HST_INT_EN_CLR(MTK_INT_EN_HST_CLR(base),
							  REG_FLD_MSK(ISTAT_HST_FLD_P_ATR_EVT));
	} else {
		/* FALSE means UNMASK/enable interrupt !!!*/
		if (likely(intr_type <= END_EXT_INT))
			INT_EN_HST_SET_HST_INT_EN_SET(MTK_INT_EN_HST_SET(base),
						      (1 <<
						       (PCIE_EXT_INTERRUPT_OFFSET +
							intr_type)));
		else if (intr_type == A_ATR_INT)
			INT_EN_HST_SET_HST_INT_EN_SET(MTK_INT_EN_HST_SET(base),
						      REG_FLD_MSK(INT_EN_HST_FLD_A_ATR_EVT_EN));
		else if (intr_type == P_ATR_INT)
			INT_EN_HST_SET_HST_INT_EN_SET(MTK_INT_EN_HST_SET(base),
						      REG_FLD_MSK(INT_EN_HST_FLD_P_ATR_EVT_EN));
	}
}

int mtk_pcie_control_atr_event(struct mtk_pci_dev *mtk_dev,
			       enum pcie_int atr_type, u32 operation)
{
	PPCIE_MAC_IREG_REGS base;

	if (atr_type < A_ATR_INT || atr_type > P_ATR_INT) {
		MTK_ERR_LOG(TAG, "atr_type %d does not exist\n", atr_type);
		return 0;
	}

	if (mtk_dev->pdev->msix_enabled)
		return mtk_pcie_control_atr_event_msix(mtk_dev, atr_type, operation);

	base = mtk_dev->base_addr.pcie_mac_ireg_base;
	if (operation == OPERATION_GET) {
		if (atr_type == A_ATR_INT)
			return ISTAT_HST_GET_A_ATR_EVT(MTK_ISTAT_HST(base));
		else if (atr_type == P_ATR_INT)
			return ISTAT_HST_GET_P_ATR_EVT(MTK_ISTAT_HST(base));
	} else if (operation == OPERATION_CLEAR) {
		if (atr_type == A_ATR_INT)
			ISTAT_HST_SET_A_ATR_EVT(MTK_ISTAT_HST(base), 0xF);
		else if (atr_type == P_ATR_INT)
			ISTAT_HST_SET_P_ATR_EVT(MTK_ISTAT_HST(base), 0xF);
	} else {
		MTK_ERR_LOG(TAG, "Operation %d does not exist\n", operation);
	}
	return 0;
}

/* Set mask from 0 to 1 to mask or unmask all intr en.
 * Keep input flexibility for masking single intr en.
 */
void mtk_pcie_set_host_int_en_mask(PPCIE_MAC_IREG_REGS pbase, u32 mask)
{
	if (!mask)
		INT_EN_HST_SET_HOST_INT_ENABLE(MTK_INT_EN_HST(pbase), 0xFF77FFFF);
	else
		INT_EN_HST_SET_HOST_INT_ENABLE(MTK_INT_EN_HST(pbase), (u32)0x0);
}

inline unsigned int mtk_pcie_msix_status_get(PPCIE_MAC_IREG_REGS pbase)
{
	MTK_INFO_LOG(TAG,
		     "MSIX_ISTAT_HST_GRP0_0 0x%x, IMASK_HOST_MSIX_GRP0_0 0x%x\n",
		     MTK_MSIX_ISTAT_HST_GRP0_0(pbase),
		     MTK_IMASK_HOST_MSIX_GRP0_0(pbase));
	return (MTK_MSIX_ISTAT_HST_GRP0_0(pbase) &
		MTK_IMASK_HOST_MSIX_GRP0_0(pbase));
}

void mtk_pcie_msix_ctrl_cfg(PPCIE_MAC_IREG_REGS pbase, int msix_count)
{
	if (msix_count == 0)  {
		PCIE_CFG_MSIX_SET_cfg_msix_ctrl(MTK_PCIE_CFG_MSIX(pbase), 0);
	} else {
		MTK_INFO_LOG(TAG,
			     "mtk_msix_merge_set 0x%x\n", ffs(msix_count) * 2 - 1);
		PCIE_CFG_MSIX_SET_cfg_msix_ctrl(MTK_PCIE_CFG_MSIX(pbase),
						ffs(msix_count) * 2 - 1);
	}
}

int mtk_pcie_msix_irq_raw_status(PPCIE_MAC_IREG_REGS pbase, int irqno)
{
	int status;

	status = MTK_MSIX_ISTAT_HST_GRP0_0(pbase) & (1 << irqno);

	return status;
}
