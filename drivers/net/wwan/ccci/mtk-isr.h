/* SPDX-License-Identifier: GPL-2.0
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef _MTK_ISR_H_
#define _MTK_ISR_H_

#define PCIE_EXT_INT_OFFSET	24

struct mtk_pci_isr_res {
	struct mtk_pci_dev *mtk_dev;
	int isr_vector;
	int irq;
	irqreturn_t	(*isr)(int irq, void *__res);
	char	irq_descr[64];
};

struct mtk_pci_isr_res *mtk_pci_request_isr_table(int msi_count);
irqreturn_t mtk_pcie_irq(int irq, void *__res);
void mtk_pcie_isr_service_task(struct work_struct *work);
void mtk_pcie_isr_service_event_schedule(struct mtk_pci_dev *mtk_dev);

#endif /*_MTK_ISR_H_*/
