/* SPDX-License-Identifier: GPL-2.0
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __CHIP_DEF__
#define __CHIP_DEF__

/*================================ 4d75 ======================================*/

/* PCIE ID */
#define PCI_CLASS_MTK_DEVICE_CHIP	0x0D4000
#define PCI_VENDOR_ID_TEST_CHIP		0x14C3
#define PCI_DEVICE_ID_TEST_CHIP		0x4D75

/* Reg base */
#define INFRACFG_AO_DEV_CHIP		0x10001000

/* ATR setting */
#define PCIE_REG_TRSL_ADDR_CHIP		0x10000000
#define PCIE_REG_SIZE_CHIP		0x00400000 //4MB

/* AT ATR setting */
#define AT_REG_TRSL_ADDR_CHIP		0x10020000 //only cover MHCCIF range

/* IP base */
#define MHCCIF_RC_DEV_BASE_CHIP		0x10024000
#define MHCCIF_EP_DEV_BASE_CHIP		0x10025000

#define EXP_PCIE_IF_CONF		0x11460181
#define EXP_PCIE_BASIC_CONF		0x03110703

#define EXP_BAR0			0xC
#define EXP_BAR2			0x4
#define EXP_BAR4			0xC
#define EXP_BAR0_SIZE			0x8000
#define EXP_BAR2_SIZE			0x800000
#define EXP_BAR4_SIZE			0x800000

#define PCIE_MD_REMAP_SET		1

enum pcie_int {
	DPMAIF_INT = 0,
	CLDMA0_INT,
	CLDMA1_INT,
	CLDMA2_INT,
	MHCCIF_INT,
	DPMAIF2_INT,
	SAP_RGU_INT,
	CLDMA3_INT,
	END_EXT_INT = CLDMA3_INT,
	EXT_INT_NUM,
	A_ATR_INT = EXT_INT_NUM,
	P_ATR_INT,
	END_INT = P_ATR_INT,
};

#endif /*__CHIP_DEF__*/
