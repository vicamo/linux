// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#include "ccci_driver_mhccif.h"
#include "../../ccci_core/ccci_debug.h"

#define TAG "mhccif"

static void mhccif_hw_send(struct ccci_hw_ctrl *hw_ctrl, unsigned char qno)
{
	if (unlikely(!hw_ctrl)) {
		MTK_PR_ERR(TAG, "Invalid arguments");
		return;
	}

	MTK_DBG(hw_ctrl->mtk_dev->pdev, TAG, "qno-%d\n", qno);
	mhccif_rc2ep_swint_trigger(hw_ctrl->mtk_dev, qno);
}

static unsigned int mhccif_hw_rx_done(struct ccci_hw_ctrl *hw_ctrl,
				      unsigned int bitmask)
{
	unsigned int ch_id = 0;

	if (mhccif_ep2rc_reg_read(hw_ctrl->mtk_dev, &ch_id))
		ch_id = ch_id & bitmask;
	else
		MTK_ERR(hw_ctrl->mtk_dev->pdev, TAG, "mhccif ep2rc reg error\n");

	MTK_DBG(hw_ctrl->mtk_dev->pdev, TAG, "ch_id=%08x\n", ch_id);
	return ch_id;
}

static struct ccci_hw_ops ccci_hw_mhccif_ops = {
	.ccci_hw_send = &mhccif_hw_send,
	.ccci_hw_rx_done = &mhccif_hw_rx_done,
};

void mhccif_driver_init(struct ccci_hw_ctrl *hw_ctrl)
{
	hw_ctrl->opts = &ccci_hw_mhccif_ops;
}
