// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#include <linux/string.h>

#include "ccci_config.h"
#include "ccci_core.h"
#include "ccci_driver.h"
#include "ccci_hif.h"
#include "md_sys1_platform.h"
#include "mhccif.h"
#include "mhccif_reg.h"
#include "mtk-pci.h"

#define TAG "PLT"

/* enable/disable mhccif interrupt  */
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
		MTK_ERR_LOG(TAG, "invalid input:md_info is NULL\n");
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

	MTK_DEBUG_LOG(TAG, "CTRL_PATH hif_id = %d, CTRL1_PATH hif_id = %d\n",
		      ccci_hif_path[dev_cfg->index][HIF_PATH_CTRL],
		ccci_hif_path[dev_cfg->index][HIF_PATH_CTRL_1]);
	MTK_DEBUG_LOG(TAG, "DATA_PATH hif_id = %d ,EX_PATH hif_id = %d\n",
		      ccci_hif_path[dev_cfg->index][HIF_PATH_DATA],
		ccci_hif_path[dev_cfg->index][HIF_PATH_EX]);

	err = ccci_hif_get_hw_info(dev_cfg->index,
				   HIF_FLAG_CTRL_DATA | HIF_FLAG_EX, mtk_dev);

	return err;
}

int md_power_on(struct ccci_modem *md)
{
	MTK_DEBUG_LOG(TAG, "Hardware operation to power-on MD\n");
	return 0;
}

int ccci_modem_syssuspend(void)
{
	MTK_DEBUG_LOG(TAG, "Enter\n");
	return 0;
}

void ccci_modem_sysresume(void)
{
	MTK_DEBUG_LOG(TAG, "Enter\n");
}

void ccci_dummy_register_val_write(struct ccci_modem *md, int n)
{
	if (unlikely(!md || !md->mtk_dev)) {
		MTK_ERR_LOG(TAG, "Invalid arguments\n");
		return;
	}
	REG_IO_WRITE32(MTK_REG_BASE_PCIE_DBG_7(md->mtk_dev->base_addr.pcie_mac_ireg_base),
		       n);
}

u32 ccci_dummy_register_val_get(struct ccci_modem *md, int n)
{
	if (unlikely(!md || !md->mtk_dev)) {
		MTK_ERR_LOG(TAG, "Invalid arguments\n");
		return -EINVAL;
	}

	return REG_IO_READ32(MTK_REG_BASE_PCIE_DBG_7(md->mtk_dev->base_addr.pcie_mac_ireg_base));
}
