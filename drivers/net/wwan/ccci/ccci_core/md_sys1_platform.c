// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#include <linux/string.h>

#include "ccci_config.h"
#include "ccci_core.h"
#include "md_sys1_platform.h"
#include "../hif/ccci_hw_driver/ccci_driver.h"
#include "../hif/ccci_hif.h"
#include "../mhccif/mhccif.h"
#include "../mhccif/mhccif_reg.h"
#include "../mtk_pci.h"

#define TAG "PLT"

/* enable/disable mhccif interrupt */
void md_mhccif_mask_set(struct ccci_modem *md, u32 bitmask, bool ismask)
{
	if (ismask)
		mhccif_mask_set(md->mtk_dev, bitmask);
	else
		mhccif_mask_clr(md->mtk_dev, bitmask);
}

int md_get_mdsys1_hw_info(struct mtk_pci_dev *mtk_dev,
			  struct ccci_dev_cfg *dev_cfg, struct ccci_modem *md)
{
	int err;
	struct md_sys1_info *md_info = (struct md_sys1_info *)md->private_data;

	if (!md_info) {
		MTK_ERR(mtk_dev->pdev, TAG, "invalid input:md_info is NULL\n");
		return -1;
	}
	memset(dev_cfg, 0, sizeof(struct ccci_dev_cfg));
	dev_cfg->index = 0;
	dev_cfg->capability = 0x6;

	/* Configure Modem sys control, data, exception path id */
	ccci_hif_path[dev_cfg->index][HIF_PATH_CTRL] = HIF_ID_CLDMA_PCIE;
	ccci_hif_path[dev_cfg->index][HIF_PATH_CTRL_1] = HIF_ID_CLDMA0_PCIE;

	ccci_hif_path[dev_cfg->index][HIF_PATH_DATA] = HIF_ID_DPMAIF_PCIE;
	ccci_hif_path[dev_cfg->index][HIF_PATH_EX] = HIF_ID_PCIE;

	MTK_DBG(mtk_dev->pdev, TAG, "CTRL_PATH hif_id = %d, CTRL1_PATH hif_id = %d\n",
		ccci_hif_path[dev_cfg->index][HIF_PATH_CTRL],
		ccci_hif_path[dev_cfg->index][HIF_PATH_CTRL_1]);
	MTK_DBG(mtk_dev->pdev, TAG, "DATA_PATH hif_id = %d ,EX_PATH hif_id = %d\n",
		ccci_hif_path[dev_cfg->index][HIF_PATH_DATA],
		ccci_hif_path[dev_cfg->index][HIF_PATH_EX]);

	err = ccci_hif_get_hw_info(dev_cfg->index,
				   HIF_FLAG_CTRL_DATA | HIF_FLAG_EX, mtk_dev);

	return err;
}

int md_power_on(struct ccci_modem *md)
{
	MTK_DBG(md->mtk_dev->pdev, TAG, "Hardware operation to power-on MD\n");
	return 0;
}

int ccci_modem_syssuspend(void)
{
	MTK_PR_DBG(TAG, "Enter\n");
	return 0;
}

void ccci_modem_sysresume(void)
{
	MTK_PR_DBG(TAG, "Enter\n");
}

void ccci_dummy_register_val_write(struct ccci_modem *md, int n)
{
	if (unlikely(!md || !md->mtk_dev)) {
		MTK_PR_ERR(TAG, "Invalid arguments\n");
		return;
	}
	iowrite32(n, IREG_BASE(md->mtk_dev) + PCIE_DEBUG_DUMMY_7);
}

u32 ccci_dummy_register_val_get(struct ccci_modem *md, int n)
{
	if (unlikely(!md || !md->mtk_dev)) {
		MTK_PR_ERR(TAG, "Invalid arguments\n");
		return -EINVAL;
	}

	return ioread32(IREG_BASE(md->mtk_dev) + PCIE_DEBUG_DUMMY_7);
}
