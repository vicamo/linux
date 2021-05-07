// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#include <linux/io.h>
#include <linux/msi.h>
#include <linux/pci.h>

#include "../mtk_pci.h"
#include "../mtk_pcie.h"
#include "../mtk_atr.h"
#include "../mtk_util_log.h"
#include "mtk_pcie_mac.h"

#define TAG	("PCIE")

static void mtk_disable_atr_table(void __iomem *pbase, enum atr_src_port port,
				  u32 table)
{
	u8 *reg;
	u32 val;
	int offset;

	MTK_PR_DBG(TAG, "Disable ATR port %d table %d:\n", port, table);

	/* Calculate table offset */
	offset = (ATR_PORT_OFFSET * port) + (ATR_TABLE_OFFSET * table);

	/* Disable table by SRC_ADDR_L */
	reg = (u8 *)(pbase + ATR_PCIE_WIN0_T0_ATR_PARAM_SRC_ADDR_LSB) + offset;
	val = 0x0;
	iowrite32(val, reg);

	/* Flush the disable ATR operation */
	mb();
}

static void mtk_disable_all_atr_table(void __iomem *pbase,
				      enum atr_src_port port)
{
	int i;

	for (i = 0; i < ATR_TABLE_NUM_PER_ATR; i++)
		mtk_disable_atr_table(pbase, port, i);
}

static int mtk_setup_atr(void __iomem *pbase, struct mtk_atr_config *cfg)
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
			MTK_PR_ERR(TAG, "[%s]Src addr is not aligned to size\n", __FILE__);
			return -1;
		}

		if (cfg->trsl_addr & (cfg->size - 1)) {
			MTK_PR_ERR(TAG, "[%s]Trsl addr %llx not aligned to size %llx\n",
				   __FILE__, cfg->trsl_addr, cfg->size - 1);
			return -1;
		}
	}

	MTK_PR_INFO(TAG, "Set up ATR:\n");
	MTK_PR_INFO(TAG, "src addr 0x%0lx, trsl addr 0x%0lx\n",
		    (unsigned long)cfg->src_addr, (unsigned long)cfg->trsl_addr);
	MTK_PR_INFO(TAG, "size 0x%0lx, port type %d, port num %d\n",
		    (unsigned long)cfg->size, cfg->type, cfg->port);
	MTK_PR_INFO(TAG, "table %d, trsl id %d, trsf param 0x%x, transparent 0x%x\n",
		    cfg->table, cfg->trsl_id, cfg->trsf_param, cfg->transparent);
	MTK_PR_INFO(TAG, "pos %d, atr_size %d\n", pos, atr_size);

	/* Calculate table offset */
	offset = (ATR_PORT_OFFSET * cfg->port) +
		(ATR_TABLE_OFFSET * cfg->table);

	/* SRC_ADDR_H */
	reg = (u8 *)(pbase + ATR_PCIE_WIN0_T0_SRC_ADDR_MSB) + offset;
	val = (u32)(cfg->src_addr >> 32);
	iowrite32(val, reg);

	/* TRSL_ADDR_L */
	reg = (u8 *)(pbase + ATR_PCIE_WIN0_T0_TRSL_ADDR_LSB) + offset;
	val = (u32)(cfg->trsl_addr & 0xFFFFF000);
	iowrite32(val, reg);

	/* TRSL_ADDR_H */
	reg = (u8 *)(pbase + ATR_PCIE_WIN0_T0_TRSL_ADDR_MSB) + offset;
	val = (u32)(cfg->trsl_addr >> 32);
	iowrite32(val, reg);

	/* TRSL_PARAM */
	reg = (u8 *)(pbase + ATR_PCIE_WIN0_T0_TRSL_PARAM) + offset;
	val = (cfg->trsf_param << 16) | cfg->trsl_id;
	iowrite32(val, reg);

	/* SRC_ADDR_L */
	reg = (u8 *)(pbase + ATR_PCIE_WIN0_T0_ATR_PARAM_SRC_ADDR_LSB) + offset;
	val = (u32)(cfg->src_addr & 0xFFFFF000) | (atr_size << 1) | 0x1;
	iowrite32(val, reg);

	/* Read back to ensure ATR is set */
	val = ioread32(reg);

	/* Flush the ATR configuration.
	 * After this, MMIO of BAR2/3 would be used by upper layer
	 */
	mb();

	return 0;
}

int mtk_pcie_atr_init(struct pci_dev *dev)
{
	struct mtk_pci_dev *mtk_dev;
	struct mtk_atr_config cfg;
	u32 i;

	MTK_INFO(dev, TAG, "Init ATR tables\n");

	mtk_dev = pci_get_drvdata(dev);

	/* Disable all ATR table for all ports */
	for (i = ATR_SRC_PCI_WIN0; i <= ATR_SRC_AXIS_3 ; i++)
		mtk_disable_all_atr_table(IREG_BASE(mtk_dev),
					  i);

	/* Config ATR for RC to access device's register */
	MTK_INFO(dev, TAG, "Setup BAR %d reg ATR\n", PCIE_REG_BAR);
	cfg.src_addr = mtk_dev->resource_start[PCIE_REG_BAR];
	cfg.size = PCIE_REG_SIZE;
	cfg.trsl_addr = PCIE_REG_TRSL_ADDR_CHIP;
	cfg.type = ATR_PCI2AXI;
	cfg.port = PCIE_REG_PORT;
	cfg.table = PCIE_REG_TABLE_NUM;
	cfg.trsl_id = PCIE_REG_TRSL_PORT;
	cfg.trsf_param = 0x0;
	cfg.transparent = 0x0;
	mtk_disable_all_atr_table(IREG_BASE(mtk_dev),
				  cfg.port);
	mtk_setup_atr(IREG_BASE(mtk_dev), &cfg);

	/* Update translation base */
	mtk_dev->base_addr.pcie_dev_reg_trsl_addr = PCIE_REG_TRSL_ADDR_CHIP;

	/* Config ATR for EP to access RC's memory */
	for (i = PCIE_DEV_DMA_PORT_START; i <= PCIE_DEV_DMA_PORT_END; i++) {
		MTK_INFO(dev, TAG, "Setup port %d dev dma ATR\n", i);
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
		mtk_disable_all_atr_table(IREG_BASE(mtk_dev),
					  cfg.port);
		mtk_setup_atr(IREG_BASE(mtk_dev), &cfg);
	}

	return 0;
}

inline void mtk_pcie_intr_enable(void __iomem *pbase, bool enable)
{
	union istat_hst_ctrl istat = (union istat_hst_ctrl)(ioread32(pbase + ISTAT_HST_CTRL));

	if (enable)
		istat.bits.ISTAT_HST_DIS = 0;
	else
		istat.bits.ISTAT_HST_DIS = 1;
	iowrite32(istat.raw, pbase + ISTAT_HST_CTRL);
}

bool mtk_pcie_int_judge(void __iomem *pbase, u32 *ret_status)
{
	union int_hst status;
	union int_hst int_en;

	status = (union int_hst)ioread32(pbase + ISTAT_HST);
	int_en = (union int_hst)ioread32(pbase + INT_EN_HST);

	/* Check if the interrupt is shared with other device */
	if (unlikely(!status.raw))
		return false;

	*ret_status = 0;

	/* SAP RGU interrupt */
	if (unlikely(status.bits.SAP_RGU_INT & int_en.bits.SAP_RGU_INT)) {
		MTK_PR_INFO(TAG, "SAP RGU interrupt triggered(0x%x, 0x%x)\n",
			    status.bits.SAP_RGU_INT, int_en.bits.SAP_RGU_INT);
		*ret_status |= 1 << SAP_RGU_INT;
	}

	/* SW interrupt */
	if (unlikely(status.bits.MHCCIF_INT & int_en.bits.MHCCIF_INT)) {
		MTK_PR_INFO(TAG, "MHCCIF interrupt triggered(0x%x, 0x%x)\n",
			    status.bits.MHCCIF_INT, int_en.bits.MHCCIF_INT);
		*ret_status |= 1 << MHCCIF_INT;
	}

	/* CLDMA2 interrupt */
	if (unlikely(status.bits.CLDMA2_INT & int_en.bits.CLDMA2_INT)) {
		MTK_PR_INFO(TAG, "CLDMA2 interrupt triggered(0x%x, 0x%x)\n",
			    status.bits.CLDMA2_INT, int_en.bits.CLDMA2_INT);
		*ret_status |= 1 << CLDMA2_INT;
	}

	/* CLDMA1 interrupt */
	if (unlikely(status.bits.CLDMA1_INT & int_en.bits.CLDMA1_INT)) {
		MTK_PR_INFO(TAG, "CLDMA1 interrupt triggered(0x%x, 0x%x)\n",
			    status.bits.CLDMA1_INT, int_en.bits.CLDMA1_INT);
		*ret_status |= 1 << CLDMA1_INT;
	}

	/* CLDMA0 interrupt */
	if (unlikely(status.bits.CLDMA0_INT & int_en.bits.CLDMA0_INT)) {
		MTK_PR_INFO(TAG, "CLDMA0 interrupt triggered(0x%x, 0x%x)\n",
			    status.bits.CLDMA0_INT, int_en.bits.CLDMA0_INT);
		*ret_status |= 1 << CLDMA0_INT;
	}

	/* DPMAIF interrupt */
	if (likely(status.bits.DPMAIF_INT & int_en.bits.DPMAIF_INT)) {
		MTK_PR_INFO(TAG, "DPMAIF interrupt triggered(0x%x, 0x%x)\n",
			    status.bits.DPMAIF_INT, int_en.bits.DPMAIF_INT);
		*ret_status |= 1 << DPMAIF_INT;
	}

	/* CLDMA3 interrupt */
	if (unlikely(status.bits.CLDMA3_INT & int_en.bits.CLDMA3_INT)) {
		MTK_PR_INFO(TAG, "CLDMA0 interrupt triggered(0x%x, 0x%x)\n",
			    status.bits.CLDMA3_INT, int_en.bits.CLDMA3_INT);
		*ret_status |= 1 << CLDMA3_INT;
	}

	/* DPMAIF2 interrupt */
	if (likely(status.bits.DPMAIF2_INT & int_en.bits.DPMAIF2_INT)) {
		MTK_PR_INFO(TAG, "DPMAIF2 interrupt triggered(0x%x, 0x%x)\n",
			    status.bits.DPMAIF2_INT, int_en.bits.DPMAIF2_INT);
		*ret_status |= 1 << DPMAIF2_INT;
	}

	/* A_ATR_EVT interrupt */
	if (unlikely(status.bits.A_ATR_EVT & int_en.bits.A_ATR_EVT)) {
		MTK_PR_INFO(TAG,
			    "PCIE A_ATR_EVT interrupt triggered(0x%x, 0x%x)\n",
			    status.bits.A_ATR_EVT, int_en.bits.A_ATR_EVT);
		*ret_status |= 1 << A_ATR_INT;
	}

	/* P_ATR_EVT interrupt */
	if (unlikely(status.bits.P_ATR_EVT & int_en.bits.P_ATR_EVT)) {
		MTK_PR_INFO(TAG,
			    "PCIE P_ATR_EVT interrupt triggered(0x%x, 0x%x)\n",
			    status.bits.P_ATR_EVT, int_en.bits.P_ATR_EVT);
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
	mask_bits = ioread32(desc->mask_base + offset);

	mask_bits &= ~PCI_MSIX_ENTRY_CTRL_MASKBIT;
	if (flag)
		mask_bits |= PCI_MSIX_ENTRY_CTRL_MASKBIT;
	iowrite32(mask_bits, desc->mask_base + offset);
}

void mtk_pcie_set_int_mask(struct mtk_pci_dev *mtk_dev, enum pcie_int intr_type, bool mask)
{
	void __iomem *treg;
	union int_hst new_values;

	if (unlikely(intr_type > END_INT)) {
		MTK_ERR(mtk_dev->pdev, TAG,
			"intr_type %d does not exist while setting int mask %d\n",
			intr_type, mask);

		return;
	}

	if (mtk_dev->pdev->msix_enabled) {
		if (mask)
			treg = IREG_BASE(mtk_dev) + IMASK_HOST_MSIX_CLR_GRP0_0;
		else
			treg = IREG_BASE(mtk_dev) + IMASK_HOST_MSIX_SET_GRP0_0;
	} else {
		/* TRUE means MASK/disable interrupt !!!*/
		/* FALSE means UNMASK/enable interrupt !!!*/
		if (mask)
			treg = IREG_BASE(mtk_dev) + INT_EN_HST_CLR;
		else
			treg = IREG_BASE(mtk_dev) + INT_EN_HST_SET;
	}

	new_values.raw = 0;
	if (likely(intr_type <= END_EXT_INT))
		new_values.raw = 1 << (PCIE_EXT_INTERRUPT_OFFSET + intr_type);
	else if (intr_type == A_ATR_INT)
		new_values.bits.A_ATR_EVT = 0xF;
	else if (intr_type == P_ATR_INT)
		new_values.bits.P_ATR_EVT = 0xF;

	iowrite32(new_values.raw, treg);
}

int mtk_pcie_control_atr_event(struct mtk_pci_dev *mtk_dev,
			       enum pcie_int atr_type, u32 operation)
{
	void __iomem *treg;
	union int_hst istat;

	if (atr_type < A_ATR_INT || atr_type > P_ATR_INT) {
		MTK_ERR(mtk_dev->pdev, TAG, "atr_type %d does not exist\n", atr_type);
		return 0;
	}

	if (mtk_dev->pdev->msix_enabled)
		treg = IREG_BASE(mtk_dev) + ISTAT_HST;
	else
		treg = IREG_BASE(mtk_dev) + MSIX_ISTAT_HST_GRP0_0;

	istat.raw = 0;
	if (operation == OPERATION_GET) {
		if (atr_type == A_ATR_INT)
			istat.bits.A_ATR_EVT = ((union int_hst *)treg)->bits.A_ATR_EVT;
		else if (atr_type == P_ATR_INT)
			istat.bits.P_ATR_EVT = ((union int_hst *)treg)->bits.P_ATR_EVT;
		return istat.raw;
	} else if (operation == OPERATION_CLEAR) {
		if (atr_type == A_ATR_INT) {
			istat.bits.A_ATR_EVT = 0xF;
			iowrite32(istat.raw, treg);
		} else if (atr_type == P_ATR_INT) {
			istat.bits.P_ATR_EVT = 0xF;
			iowrite32(istat.raw, treg);
		}
	} else {
		MTK_ERR(mtk_dev->pdev, TAG, "Operation %d does not exist\n", operation);
	}
	return 0;
}

/* Set mask from 0 to 1 to mask or unmask all intr en.
 * Keep input flexibility for masking single intr en.
 */
void mtk_pcie_set_host_int_en_mask(void __iomem *pbase, u32 mask)
{
	void __iomem *treg = pbase + INT_EN_HST;

	if (!mask)
		iowrite32(0xFF77FFFF, treg);
	else
		iowrite32((u32)0x0, treg);
}

inline unsigned int mtk_pcie_msix_status_get(void __iomem *pbase)
{
	MTK_PR_INFO(TAG,
		    "MSIX_ISTAT_HST_GRP0_0 0x%x, IMASK_HOST_MSIX_GRP0_0 0x%x\n",
		    ioread32(pbase + MSIX_ISTAT_HST_GRP0_0),
		    ioread32(pbase + IMASK_HOST_MSIX_GRP0_0));
	return (ioread32(pbase + MSIX_ISTAT_HST_GRP0_0) &
		ioread32(pbase + IMASK_HOST_MSIX_GRP0_0));
}

void mtk_pcie_msix_ctrl_cfg(void __iomem *pbase, int msix_count)
{
	if (msix_count == 0)  {
		iowrite32(0, pbase + PCIE_CFG_MSIX);
	} else {
		MTK_PR_INFO(TAG,
			    "mtk_msix_merge_set 0x%x\n", ffs(msix_count) * 2 - 1);
		iowrite32(ffs(msix_count) * 2 - 1, pbase + PCIE_CFG_MSIX);
	}
}

int mtk_pcie_msix_irq_raw_status(void __iomem *pbase, int irqno)
{
	return ioread32(pbase + MSIX_ISTAT_HST_GRP0_0) & (1 << irqno);
}
