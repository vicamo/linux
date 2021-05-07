/* SPDX-License-Identifier: GPL-2.0
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef MTK_PCI_DRV_H
#define MTK_PCI_DRV_H

extern unsigned int mtk_log_level;

struct mtk_pcie_attribute {
	struct attribute attr;
	struct mtk_pci_dev *mtk_dev;
	 ssize_t (*show)(struct mtk_pci_dev *mtk_dev, char *buf);
	 ssize_t (*store)(struct mtk_pci_dev *mtk_dev,
			  const char *buf, size_t n);
};

int mtk_pcie_attr_init(struct pci_dev *pdev);
void mtk_pcie_attr_remove(struct pci_dev *pdev);

#define MTK_PCIE_FUNCTION_NUMBER   "mtk_pcie"

#endif
