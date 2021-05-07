/* SPDX-License-Identifier: GPL-2.0
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __MTK_PCI_EXT_H__
#define __MTK_PCI_EXT_H__
#include "m8x75/chip_def.h"

typedef int (*mtk_pci_sw_intr_callback)(void *param);
typedef int (*mtk_pci_intr_callback)(void *param);
typedef int (*mtk_pci_event_callback)(u32 pci_event, void *param);

int mtk_pcie_register_mhccif_ext_int_callback(struct mtk_pci_dev *mtk_dev,
					      enum pcie_int ext_int, u32 bitmask,
					      mtk_pci_sw_intr_callback intr_callback,
					      void *param);
int mtk_pcie_register_ext_int_callback(struct mtk_pci_dev *mtk_dev,
				       enum pcie_int ext_int,
				       mtk_pci_intr_callback intr_callback,
				       void *param);
int mtk_pcie_register_event_callback(struct mtk_pci_dev *mtk_dev,
				     mtk_pci_event_callback event_callback,
				     void *param);
int mtk_pcie_set_ext_int_mask(struct mtk_pci_dev *mtk_dev,
			      enum pcie_int ext_int, bool mask);
int mtk_pcie_clr_ext_int_sts(struct mtk_pci_dev *mtk_dev,
			     enum pcie_int ext_int);

#endif /* __MTK_PCI_EXT_H__ */
