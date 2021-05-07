// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#include "mtk_pci.h"
#include "mtk_pci_ext.h"
#include "mtk_pcie.h"
#include "mtk_util_log.h"
#include "m8x75/mtk_pcie_mac.h"
#include "m8x75/pcie_mac_ireg_c_header.h"

#define TAG	("PCIE")

int mtk_pcie_register_ext_int_callback(struct mtk_pci_dev *mtk_dev,
				       enum pcie_int ext_int,
				       mtk_pci_intr_callback intr_callback,
				       void *param)
{
	if (!mtk_dev) {
		MTK_PR_ERR(TAG,
			   "Ext interrupt ID %d mtk_dev is NULL\n", ext_int);
		return -1;
	}

	if (ext_int > END_EXT_INT) {
		MTK_ERR(mtk_dev->pdev, TAG,
			"Ext interrupt ID %d does not exist\n", ext_int);
		return -1;
	}
	if (!intr_callback) {
		MTK_ERR(mtk_dev->pdev, TAG,
			"Ext interrupt ID %d callback is NULL\n", ext_int);
		return -1;
	}
	MTK_DBG(mtk_dev->pdev, TAG, "Register ext interrupt ID %d callback 0x%p\n",
		ext_int, intr_callback);

	mtk_dev->intr_callback[ext_int] = intr_callback;
	mtk_dev->callback_param[ext_int] = param;

	return 0;
}

int mtk_pcie_register_mhccif_ext_int_callback(struct mtk_pci_dev *mtk_dev,
					      enum pcie_int ext_int, u32 bitmask,
					      mtk_pci_sw_intr_callback intr_callback,
					      void *param)
{
	int i;

	if (!mtk_dev) {
		MTK_PR_ERR(TAG,
			   "Ext interrupt ID %d mtk_dev is NULL\n", ext_int);
		return -1;
	}

	/* mhccif can't register to itself */
	if (ext_int == MHCCIF_INT) {
		MTK_ERR(mtk_dev->pdev, TAG,
			"Ext interrupt shouldn't be MHCCIF_INT\n");
		return -1;
	}

	if (ext_int > END_EXT_INT) {
		MTK_ERR(mtk_dev->pdev, TAG,
			"Ext interrupt ID %d does not exist\n", ext_int);
		return -1;
	}
	if (bitmask == 0) {
		MTK_ERR(mtk_dev->pdev, TAG,
			"Ext interrupt ID %d register a bitmask 0\n",
			ext_int);
		return -1;
	}
	if (!intr_callback) {
		MTK_ERR(mtk_dev->pdev, TAG,
			"Ext interrupt ID %d callback is NULL\n", ext_int);
		return -1;
	}
	for (i = 0; i <= END_EXT_INT; i++) {
		if (mtk_dev->mhccif_bitmask[i] & bitmask) {
			MTK_ERR(mtk_dev->pdev, TAG,
				"Ext interrupt %d:%d overlaps with ext num %d:%d\n",
				ext_int, bitmask, i,
				mtk_dev->mhccif_bitmask[i]);
			return -1;
		}
	}
	MTK_DBG(mtk_dev->pdev, TAG, "ID %d, bitmask %d\n", ext_int, bitmask);
	mtk_dev->mhccif_callback[ext_int] = intr_callback;
	mtk_dev->mhccif_bitmask[ext_int] = bitmask;
	mtk_dev->mhccif_callback_param[ext_int] = param;
	return 0;
}

int mtk_pcie_register_event_callback(struct mtk_pci_dev *mtk_dev,
				     mtk_pci_event_callback event_callback,
				     void *param)
{
	if (!event_callback) {
		MTK_ERR(mtk_dev->pdev, TAG, "invalid input\n");
		return -1;
	}
	mtk_dev->event_callback = event_callback;
	mtk_dev->event_callback_param = param;
	return 0;
}

int mtk_pcie_set_ext_int_mask(struct mtk_pci_dev *mtk_dev,
			      enum pcie_int ext_int, bool mask)
{
	if (!mtk_dev) {
		MTK_PR_ERR(TAG,
			   "Ext interrupt ID %d mtk_dev is NULL\n", ext_int);
		return -1;
	}

	if (unlikely(ext_int > END_EXT_INT)) {
		MTK_ERR(mtk_dev->pdev, TAG,
			"Ext interrupt ID %d does not exist\n", ext_int);
		return -1;
	}

	mtk_pcie_set_int_mask(mtk_dev, ext_int, mask);

	/* make sure the interrupt mask set is done before upper layer carry on other process */
	mb();

	return 0;
}

int mtk_pcie_clr_ext_int_sts(struct mtk_pci_dev *mtk_dev, enum pcie_int ext_int)
{
	if (!mtk_dev) {
		MTK_PR_ERR(TAG,
			   "Ext interrupt ID %d mtk_dev is NULL\n", ext_int);
		return -1;
	}

	if (unlikely(ext_int > END_EXT_INT)) {
		MTK_ERR(mtk_dev->pdev, TAG,
			"Ext interrupt ID %d does not exist\n", ext_int);
		return -1;
	}

	if (mtk_dev->pdev->msix_enabled)
		PCIE_EXT_INT_MSIX_CLR_SET(IREG_BASE(mtk_dev), ext_int);
	else
		PCIE_EXT_INT_CLR_SET(IREG_BASE(mtk_dev), ext_int);

	/* make sure the interrupt status clear is done before upper layer carry on other process */
	mb();
	return 0;
}
