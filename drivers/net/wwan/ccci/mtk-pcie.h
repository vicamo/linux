/* SPDX-License-Identifier: GPL-2.0
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __MTK_PCIE_H__
#define __MTK_PCIE_H__

/* Capability ID */
#define PCI_EXT_CAP_ID_L1PMSS			0x1E
/* L1 PM Substates Capabilities Register */
#define PCI_L1PMSS_CAP				4
/* PCI-PM L1.2 is supported */
#define PCI_L1PM_CAP_PCIPM_L12			0x00000001
/* PCI-PM L1.1 is supported */
#define PCI_L1PM_CAP_PCIPM_L11			0x00000002
/* ASPM L1.2 is supported */
#define PCI_L1PM_CAP_ASPM_L12			0x00000004
/* ASPM L1.1 is supported */
#define PCI_L1PM_CAP_ASPM_L11			0x00000008
/* support L1 PM Substates */
#define PCI_L1PM_CAP_L1PM_SS			0x00000010
/* port common mode restore time */
#define PCI_L1PM_CAP_PORT_CMR_TIME_MASK		0x0000FF00
/* Port T_POWER_ON Scale */
#define PCI_L1PM_CAP_PWR_ON_SCALE_MASK		0x00030000
/* Port T_POWER_ON Value */
#define PCI_L1PM_CAP_PWR_ON_VALUE_MASK		0x00F80000
/* L1 PM Substates Control 1 Register */
#define PCI_L1PMSS_CTR1				8
/* PCI-PM L1.2 Enable */
#define PCI_L1PM_CTR1_PCIPM_L12_EN		0x00000001
/* PCI-PM L1.1 Enable */
#define PCI_L1PM_CTR1_PCIPM_L11_EN		0x00000002
/* ASPM L1.2 Enable */
#define PCI_L1PM_CTR1_ASPM_L12_EN		0x00000004
/* ASPM L1.1 Enable */
#define PCI_L1PM_CTR1_ASPM_L11_EN		0x00000008
/* port common mode restore time */
#define PCI_L1PM_CTR1_CMR_TIME_MASK		0x0000FF00
/* LTR L1.2 threshold value */
#define PCI_L1PM_CTR1_LTR_L12_TH_MASK		0x03FF0000
/* LTR L1.2 threshold scale */
#define PCI_L1PM_CTR1_LTR_L12_SCALE_MASK	0xE0000000
/* L1 PM Substates Control 2 Register */
#define PCI_L1PMSS_CTR2				8
/* Power on value scale */
#define PCI_L1PM_CTR2_PWR_ON_SCALE_MASK		0x00000003
/* Power on value */
#define PCI_L1PM_CTR2_PWR_ON_VALUE_MASK		0x000000F8
#define PCI_L1PMSS_ENABLE_MASK	            (PCI_L1PM_CTR1_PCIPM_L12_EN | \
	PCI_L1PM_CTR1_PCIPM_L11_EN |   \
	PCI_L1PM_CTR1_ASPM_L12_EN |    \
	PCI_L1PM_CTR1_ASPM_L11_EN)

#define PCI_EXP_LNKCTL2_TARGET_SPEED_MASK	0x000F
#define PCI_EXP_LNKCTL2_COMPLIANCE		0x0010
#define PCI_EXP_LNKCTL2_MODIFIED_COMPLIANCE	0x0400
#define PCI_EXP_LNKCTL2_COMPLIANCE_SOS		0x0800
#define PCI_EXP_LNKCTL2_COMPLIANCE_PRESET	0xF000
/* Equalization Complete Mask */
#define PCI_EXP_LNKSTA2_EQMASK			0x1E
/* Link Control 3 Register */
#define PCI_EXP_LNKCTL3				0x4
/* Perform Equalization */
#define PCI_EXP_LNKCTL3_EQ			0x01

#define MTK_PM_EVENT_STATUS			0x40000000

#define MTK_PCIE_SWINT_COUNT			8
#define MTK_PCIE_SWINT_OFFSET			0
#define MTK_PCIE_SWINT_END			(MTK_PCIE_SWINT_OFFSET + MTK_PCIE_SWINT_COUNT)

#define MTK_PCIE_A_ATR_OFFSET			16
#define MTK_PCIE_A_ATR_END			20
#define MTK_PCIE_P_ATR_OFFSET			20
#define MTK_PCIE_P_ATR_END			24

enum mtk_bar_num {
	BAR_0_1 = 0,
	BAR_2_3,
	BAR_4_5,
	BAR_END,
};

#endif /*__MTK_PCIE_H__*/
