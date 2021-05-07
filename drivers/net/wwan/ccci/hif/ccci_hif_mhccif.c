// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#include <linux/kernel.h>
#include <linux/err.h>
#include <linux/slab.h>

#include "ccci_hw_driver/ccci_driver.h"
#include "ccci_hw_driver/ccci_driver_mhccif.h"
#include "ccci_hif_mhccif.h"

#define TAG "mhccif"

int ccci_mhccif_ex_handshake(unsigned char md_id,
			     unsigned char hif_id, enum hif_ex_stage stage)
{
	struct ccci_hw_ctrl *hw_ctrl =
		(struct ccci_hw_ctrl *)ccci_hw_ctrl_get_by_id(md_id, hif_id);

	if (unlikely(!hw_ctrl)) {
		MTK_PR_ERR(TAG, "hw_ctrl is NULL\n");
		return -1;
	}
	switch (stage) {
	case HIF_EX_INIT:
		ccci_hw_send(hw_ctrl, H2D_EXCEPTION_ACK);
		break;
	case HIF_EX_ACK:
		break;
	case HIF_EX_INIT_DONE:
		break;
	case HIF_EX_CLEARQ_DONE:
		ccci_hw_send(hw_ctrl, H2D_EXCEPTION_CLEARQ_ACK);
		break;
	case HIF_EX_CLEARQ_ACK:
		break;
	case HIF_EX_ALLQ_RESET:
		break;
	}
	return 0;
}

int ccci_mhccif_hif_init(unsigned char md_id, unsigned char hif_id)
{
	return 0;
}

int ccci_mhccif_hif_exit(unsigned char md_id, unsigned char hif_id)
{
	struct md_mhccif_ctrl *md_ctrl = NULL;

	if (unlikely(hif_id != HIF_ID_PCIE)) {
		MTK_PR_ERR(TAG, "Invalid arguments\n");
		return -EINVAL;
	}

	md_ctrl = (struct md_mhccif_ctrl *)ccci_hif_get_by_id(md_id, hif_id);
	kfree_sensitive(md_ctrl);

	/* free hw_ctrl */
	ccci_driver_uninit(md_id, hif_id);

	return 0;
}

void *ccci_mhccif_get_hw_info(unsigned char md_id,
			      unsigned int hif_id, struct mtk_pci_dev *mtk_dev)
{
	struct mhccif_hw_info *hw_info = NULL;
	struct md_mhccif_ctrl *md_ctrl = NULL;
	struct ccci_hw_ctrl *hw_ctrl = NULL;
	int ret;

	if (unlikely(!mtk_dev)) {
		MTK_PR_ERR(TAG, "Invalid arguments\n");
		return NULL;
	}

	md_ctrl = kzalloc(sizeof(*md_ctrl), GFP_KERNEL);
	ccci_hif[md_id][hif_id] = (void *)md_ctrl;
	hw_ctrl = kzalloc(sizeof(*hw_ctrl), GFP_KERNEL);
	ret = ccci_hw_ctrl_set_by_id(md_id, hif_id, hw_ctrl);

	if (hw_ctrl && md_ctrl && !ret) {
		hw_info = kzalloc(sizeof(*hw_info), GFP_KERNEL);
		if (unlikely(!hw_info))
			MTK_ERR(mtk_dev->pdev, TAG, "hw info malloc fail\n");
		md_ctrl->hif_hw_info = hw_info;
		hw_ctrl->mtk_dev = mtk_dev;
		hw_ctrl->private = (void *)hw_info;
		hw_ctrl->hif_id = hif_id;
		mhccif_driver_init(hw_ctrl);
	} else {
		MTK_ERR(mtk_dev->pdev, TAG,
			"hif_id is err, hif_id:%d, md_ctrl:%p\n",
			hif_id, md_ctrl);
		kfree(hw_ctrl);
		kfree(md_ctrl);
		return NULL;
	}

	return hw_info;
}

unsigned int ccci_mhccif_get_int_id(unsigned char md_id, unsigned char hif_id)
{
	unsigned int ch_id = 0;
	struct ccci_hw_ctrl *hw_ctrl =
		(struct ccci_hw_ctrl *)ccci_hw_ctrl_get_by_id(md_id, hif_id);

	if (unlikely(!hw_ctrl)) {
		MTK_PR_ERR(TAG, "hw_ctrl is NULL\n");
		return -1;
	}
	ch_id = ccci_hw_rx_done(hw_ctrl, 0x1803E);
	return ch_id;
}
