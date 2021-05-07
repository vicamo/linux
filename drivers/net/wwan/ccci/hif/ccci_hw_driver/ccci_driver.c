// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#include "ccci_driver.h"
#include "ccci_driver_cldma.h"
#include "ccci_driver_dpmaif.h"
#include "ccci_driver_mhccif.h"
#include "../../mtk_pci_ext.h"

#include <linux/of_irq.h>

#define TAG "CCCI_DRIVER"

struct ccci_hw_ctrl *ccci_hw_ctrl_info[MAX_MD_NUM][HIF_ID_MAX];

static int pcie_irq_cb_handler(void *data)
{
	int ret;
	struct ccci_hw_ctrl *hw_ctrl = (struct ccci_hw_ctrl *)data;
	struct cldma_hw_info *hw_info =
		(struct cldma_hw_info *)hw_ctrl->private;
	mtk_pcie_set_ext_int_mask(hw_ctrl->mtk_dev, hw_info->cldma_phy_interrupt_id, true);
	mtk_pcie_clr_ext_int_sts(hw_ctrl->mtk_dev, hw_info->cldma_phy_interrupt_id);
	ret = hw_ctrl->irqhd.usr_hd(hw_ctrl->irqhd.param);
	mtk_pcie_clr_ext_int_sts(hw_ctrl->mtk_dev, hw_info->cldma_phy_interrupt_id);
	mtk_pcie_set_ext_int_mask(hw_ctrl->mtk_dev, hw_info->cldma_phy_interrupt_id, false);

	return ret;
}

static void register_isr_pcie(struct ccci_hw_ctrl *hw_ctrl,
			      int (*handler_func)(void *), void *param)
{
	struct cldma_hw_info *hw_info =
		(struct cldma_hw_info *)hw_ctrl->private;

	hw_ctrl->irqhd.param = param;
	hw_ctrl->irqhd.usr_hd = handler_func;
	/* registers CLDMA callback isr with PCIE driver */
	mtk_pcie_register_ext_int_callback(hw_ctrl->mtk_dev, hw_info->cldma_phy_interrupt_id,
					   pcie_irq_cb_handler, (void *)hw_ctrl);
	mtk_pcie_clr_ext_int_sts(hw_ctrl->mtk_dev, hw_info->cldma_phy_interrupt_id);
}

static void enable_irq_pcie(struct ccci_hw_ctrl *hw_ctrl)
{
	struct cldma_hw_info *hw_info =
		(struct cldma_hw_info *)hw_ctrl->private;

	if (mtk_pcie_set_ext_int_mask(hw_ctrl->mtk_dev, hw_info->cldma_phy_interrupt_id,
				      false) != 0)
		MTK_ERR(hw_ctrl->mtk_dev->pdev, TAG, "demask DPMAIF interrupt failed!");
}

static void disable_irq_pcie(struct ccci_hw_ctrl *hw_ctrl)
{
	struct cldma_hw_info *hw_info =
		(struct cldma_hw_info *)hw_ctrl->private;

	if (mtk_pcie_set_ext_int_mask(hw_ctrl->mtk_dev, hw_info->cldma_phy_interrupt_id,
				      true) != 0)
		MTK_ERR(hw_ctrl->mtk_dev->pdev, TAG, "mask DPMAIF interrupt failed!");
}

struct cldma_hw_info *cldma_driver_init(struct ccci_hw_ctrl *hw_ctrl)
{
	struct cldma_hw_info *hw_info = NULL;

	if (!hw_ctrl) {
		MTK_PR_ERR("CLDMA", "invalid input:NULL pointer!\n");
		return NULL;
	}

	if (hw_ctrl->hif_id != HIF_ID_CLDMA_PCIE &&
	    hw_ctrl->hif_id != HIF_ID_CLDMA0_PCIE)
		return NULL;

	hw_info = kzalloc(sizeof(*hw_info), GFP_KERNEL);
	if (!hw_info) {
		MTK_ERR(hw_ctrl->mtk_dev->pdev, "CLDMA",
			"failed to alloc memory for cldma hw info\n");
		return NULL;
	}
	hw_info->hw_id = hw_ctrl->hif_id;
	hw_info->hw_mode = MODE_BIT_64;
	hw_ctrl->private = (void *)hw_info;

	if (hw_ctrl->hif_id == HIF_ID_CLDMA_PCIE) {
		hw_info->cldma_phy_ao_base = CLDMA1_AO_BASE;
		hw_info->cldma_phy_pd_base = CLDMA1_PD_BASE;
		hw_info->cldma_phy_interrupt_id = CLDMA1_INT;
		hw_info->direction = AP_TO_MD;

		hw_ctrl->irqops.register_isr = register_isr_pcie;
		hw_ctrl->irqops.enable_irqs = enable_irq_pcie;
		hw_ctrl->irqops.disable_irq = disable_irq_pcie;
	} else if (hw_ctrl->hif_id == HIF_ID_CLDMA0_PCIE) {
		hw_info->cldma_phy_ao_base = CLDMA0_AO_BASE;
		hw_info->cldma_phy_pd_base = CLDMA0_PD_BASE;
		hw_info->cldma_phy_interrupt_id = CLDMA0_INT;
		hw_info->direction = AP_TO_MD;

		hw_ctrl->irqops.register_isr = register_isr_pcie;
		hw_ctrl->irqops.enable_irqs = enable_irq_pcie;
		hw_ctrl->irqops.disable_irq = disable_irq_pcie;
	}

	return hw_info;
}

struct ccci_hw_ctrl *ccci_hw_ctrl_get_by_id(unsigned char md_id, unsigned char hif_id)
{
	if (md_id >= MAX_MD_NUM || hif_id >= HIF_ID_MAX) {
		MTK_PR_ERR(CORE, "invalid input:md_id = %u, hif_id = %u\n",
			   md_id, hif_id);
		return NULL;
	}

	return ccci_hw_ctrl_info[md_id][hif_id];
}

int ccci_hw_ctrl_set_by_id(unsigned char md_id, unsigned char hif_id, struct ccci_hw_ctrl *hw_ctrl)
{
	if (md_id >= MAX_MD_NUM || hif_id >= HIF_ID_MAX) {
		MTK_PR_ERR(CORE, "invalid input:md_id = %u, hif_id = %u\n",
			   md_id, hif_id);
		return -1;
	}

	ccci_hw_ctrl_info[md_id][hif_id] = hw_ctrl;

	return 0;
}

void ccci_hw_send(struct ccci_hw_ctrl *hw_ctrl, unsigned char qno)
{
	if (hw_ctrl->opts->ccci_hw_send)
		hw_ctrl->opts->ccci_hw_send(hw_ctrl, qno);
}

unsigned int ccci_hw_rx_done(struct ccci_hw_ctrl *hw_ctrl, unsigned int bitmask)
{
	if (hw_ctrl->opts->ccci_hw_rx_done)
		return hw_ctrl->opts->ccci_hw_rx_done(hw_ctrl, bitmask);
	else
		return 0;
}

void ccci_driver_uninit(unsigned char md_id, unsigned char hif_id)
{
	struct ccci_hw_ctrl *hw_ctrl = ccci_hw_ctrl_get_by_id(md_id, hif_id);

	if (hw_ctrl) {
		switch (hif_id) {
		case HIF_ID_CLDMA_PCIE:
		case HIF_ID_CLDMA0_PCIE:
		case HIF_ID_PCIE:
			kfree_sensitive(hw_ctrl->private);
			break;
		default:
			break;
		}
		kfree_sensitive(hw_ctrl);
	}
	ccci_hw_ctrl_info[md_id][hif_id] = NULL;
}
