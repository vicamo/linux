// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#include "../mtk_pci.h"
#include "../mtk_pci_ext.h"
#include "../mtk_pcie.h"
#include "../mtk_isr.h"
#include "../mtk_util_log.h"
#include "../m8x75/pcie_mac_ireg_c_header.h"
#include "mhccif_reg.h"
#include "mhccif.h"

#ifdef TAG
#undef TAG
#endif

#define TAG		"MHCCIF"

bool mhccif_ep2rc_reg_read(struct mtk_pci_dev *mtk_dev, u32 *reg)
{
	if (!mtk_dev) {
		MTK_PR_ERR(TAG, "Fatal error:input NULL pointer mtk_dev!\n");
		return false;
	}

	if (!mtk_dev->mhccif_init_done) {
		MTK_ERR(mtk_dev->pdev, TAG,
			"Fatal error:MHCCIF not initialized, read status fail!\n");
		return false;
		}

	*reg = ioread32(REG_EP2RC_SW_INT_STS(mtk_dev->base_addr.mhccif_rc_base));

	if ((mtk_dev->pdev->current_state == PCI_D3hot ||
	     mtk_dev->pdev->current_state == PCI_D3cold) && (*reg == 0xFFFFFFFF)) {
		MTK_ERR(mtk_dev->pdev, TAG,
			"Warning: PCI STATE D3() with D2H reg all F! Discard!\n");
		return false;
	}

	return true;
}

void mhccif_mask_set(struct mtk_pci_dev *mtk_dev, u32 val)
{
	if (!mtk_dev) {
		MTK_PR_ERR(TAG, "input NULL pointer mtk_dev\n");
		return;
	}

	MTK_DBG(mtk_dev->pdev, TAG, "MHCCIF D2H mask set 0x%x\n", val);
	iowrite32(val, REG_EP2RC_SW_INT_EAP_MASK_SET(mtk_dev->base_addr.mhccif_rc_base));
}

void mhccif_mask_clr(struct mtk_pci_dev *mtk_dev, u32 val)
{
	if (!mtk_dev) {
		MTK_PR_ERR(TAG, "input NULL pointer mtk_dev\n");
		return;
	}
	MTK_DBG(mtk_dev->pdev, TAG, "MHCCIF D2H mask clear 0x%x\n", val);
	iowrite32(val, REG_EP2RC_SW_INT_EAP_MASK_CLR(mtk_dev->base_addr.mhccif_rc_base));
}

static u32 mhccif_mask_get(struct mtk_pci_dev *mtk_dev)
{
	return ioread32(REG_EP2RC_SW_INT_EAP_MASK(mtk_dev->base_addr.mhccif_rc_base));
}

static void mhccif_update_reg_trsl_addr(struct mtk_pci_dev *mtk_dev)
{
	if (!mtk_dev) {
		MTK_PR_ERR(TAG, "Fatal error:input NULL pointer mtk_dev\n");
		return;
	}

	mtk_dev->base_addr.mhccif_rc_base =
		mtk_dev->base_addr.pcie_ext_reg_base +
		MHCCIF_RC_DEV_BASE - mtk_dev->base_addr.pcie_dev_reg_trsl_addr;
	mtk_dev->base_addr.mhccif_ep_base =
		mtk_dev->base_addr.pcie_ext_reg_base +
		MHCCIF_EP_DEV_BASE - mtk_dev->base_addr.pcie_dev_reg_trsl_addr;

	MTK_DBG(mtk_dev->pdev, TAG, "MHCCIF_RC_BASE 0x%p(0x%p + 0x%x -0x%x)\n",
		mtk_dev->base_addr.mhccif_rc_base,
		mtk_dev->base_addr.pcie_ext_reg_base,
		MHCCIF_RC_DEV_BASE,
		mtk_dev->base_addr.pcie_dev_reg_trsl_addr);
}

static int mhccif_int_callback(void *param)
{
	struct mtk_pci_dev *mtk_dev = param;

	MTK_DBG(mtk_dev->pdev, TAG, "MHCCIF AT interrupt callback\n");

	set_bit(PCIE_EP2RC_SW_INT, mtk_dev->state);

	mtk_pcie_isr_service_event_schedule(mtk_dev);

	return 0;
}

int mhccif_init(void *param)
{
	struct mtk_pci_dev *mtk_dev;

	mtk_dev = (struct mtk_pci_dev *)param;
	MTK_DBG(mtk_dev->pdev, TAG, "MHCCIF init\n");

	mhccif_update_reg_trsl_addr(mtk_dev);

	/* Register MHCCHIF int handler to handle */
	mtk_dev->intr_callback[MHCCIF_INT] = mhccif_int_callback;
	mtk_dev->callback_param[MHCCIF_INT] = mtk_dev;

	mtk_dev->mhccif_init_done = true;

	return 0;
}

int mhccif_deinit(void *param)
{
	struct mtk_pci_dev *mtk_dev;

	MTK_PR_DBG(TAG, "MHCCIF deinit callback\n");

	mtk_dev = (struct mtk_pci_dev *)param;

	mtk_dev->mhccif_init_done = false;

	return 0;
}

void mtk_pcie_clear_mhccif_int(struct mtk_pci_dev *mtk_dev, u32 reg)
{
	void __iomem *mhccif_pbase;
	u32 temp_reg = 0;
	void __iomem *pbase;

	if (!mtk_dev) {
		MTK_PR_ERR(TAG, "Input NULL pointer mtk_dev\n");
		return;
	}

	pbase = IREG_BASE(mtk_dev);
	mhccif_pbase = mtk_dev->base_addr.mhccif_rc_base;

	MTK_DBG(mtk_dev->pdev, TAG, "MHCCIF ack for  %x\n", reg);

	/* Clear level 2 interrupt */
	iowrite32(reg, REG_EP2RC_SW_INT_ACK(mhccif_pbase));

	/* Read back to ensure write is done */
	if (!mhccif_ep2rc_reg_read(mtk_dev, &temp_reg))
		MTK_ERR(mtk_dev->pdev, TAG, "ERROR: mhccif cannot read register!\n");

	if (temp_reg != 0)
		MTK_DBG(mtk_dev->pdev, TAG,
			"MHCCIF reg=0x%x, possible new MHCCIF interrupt\n",
			temp_reg);
	else
		MTK_DBG(mtk_dev->pdev, TAG, "MHCCIF Successfully ack for 0x%x\n", reg);

	/* Clear level 1 interrupt */
	if (mtk_dev->pdev->msix_enabled) {
		PCIE_EXT_INT_MSIX_CLR_SET(pbase, MHCCIF_INT);
	} else {
		union int_hst istat = (union int_hst)(ioread32(pbase + ISTAT_HST));

		istat.bits.MHCCIF_INT = 1;
		iowrite32(istat.raw, pbase + ISTAT_HST);
	}
}

void mhccif_rc2ep_swint_trigger(struct mtk_pci_dev *mtk_dev, u32 channel)
{
	void __iomem *mhccif_pbase;
	u32 mask;

	if (!mtk_dev) {
		MTK_PR_ERR(TAG, "Fatal error:input NULL pointer mtk_dev\n");
		return;
	}

	mhccif_pbase = mtk_dev->base_addr.mhccif_rc_base;

	MTK_INFO(mtk_dev->pdev, TAG, "MHCCIF send sw int channel %d\n", channel);
	iowrite32(BIT(channel), REG_RC2EP_SW_BSY(mhccif_pbase));
	iowrite32(channel, REG_RC2EP_SW_TCHNUM(mhccif_pbase));

	/* Add log for ack issue */
	mask = mhccif_mask_get(mtk_dev);
	MTK_INFO(mtk_dev->pdev, TAG, "After MHCCIF send sw int channel %d , the D2H mask is %x\n",
		 channel, mask);
}
