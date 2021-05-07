/* SPDX-License-Identifier: GPL-2.0
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __PCIE_MAC_IREG_REGS_H__
#define __PCIE_MAC_IREG_REGS_H__

/* PCIE_MAC_IREG Bit Field Definitions */
union pcie_ltssm_status {
	struct {
		u32 LTSSM_DETECT              : 1;
		u32 LTSSM_POLLING             : 1;
		u32 LTSSM_CONFIGURATION       : 1;
		u32 LTSSM_RECOVERY            : 1;
		u32 LTSSM_L0                  : 1;
		u32 LTSSM_L0S                 : 1;
		u32 LTSSM_L1                  : 1;
		u32 LTSSM_L2                  : 1;
		u32 LTSSM_DISABLE             : 1;
		u32 LTSSM_LOOPBACK            : 1;
		u32 LTSSM_HOTRESET            : 1;
		u32 LINK_UNSTABLE             : 1;
		u32 L1PM_L11                  : 1;
		u32 L1PM_L12                  : 1;
		u32 LTSSM_RECOV_LOCK          : 1;
		u32 LTSSM_RECOV_EQUAL         : 1;
		u32 LTSSM_RECOV_SPEED         : 1;
		u32 LTSSM_RECOV_CFG           : 1;
		u32 RSVD1                     : 6;
		u32 LTSSM_state               : 5;
		u32 rsv_29                    : 3;
	} bits;
	u32 raw;
};

union istatus_local {
	struct {
		u32 DMA_END                   : 8;
		u32 DMA_ERROR                 : 8;
		u32 A_ATR_EVT                 : 4;
		u32 P_ATR_EVT                 : 4;
		u32 INT_EVT                   : 4;
		u32 MSG_EVT                   : 1;
		u32 AER_L2_EVT                : 1;
		u32 PM_EVT                    : 1;
		u32 ERROR_RST_EVT             : 1;
	} bits;
	u32 raw;
};

union int_hst {
	struct {
		u32 DMA_END			: 8;
		u32 DMA_ERROR			: 8;
		u32 A_ATR_EVT			: 4;
		u32 P_ATR_EVT			: 4;
		u32 DPMAIF_INT			: 1;
		u32 CLDMA0_INT			: 1;
		u32 CLDMA1_INT			: 1;
		u32 CLDMA2_INT			: 1;
		u32 MHCCIF_INT			: 1;
		u32 DPMAIF2_INT			: 1;
		u32 SAP_RGU_INT			: 1;
		u32 CLDMA3_INT			: 1;
	} bits;
	u32 raw;
};

union istat_hst_ctrl {
	struct {
		u32 ISTAT_HST_DIS		: 1;
		u32 rsv_1			: 29;
		u32 RSVD			: 2;
	} bits;
	u32 raw;
};

union pcie_misc_ctrl {
	struct {
		u32 pl_cken                   : 1;
		u32 RSVD1                     : 1;
		u32 br_cken                   : 1;
		u32 tl_cken                   : 1;
		u32 axi_cken                  : 1;
		u32 pcie_ck_dis               : 1;
		u32 pextp_mac_active_dis      : 1;
		u32 pextp_mac_sleep_dis       : 1;
		u32 rsv_8                     : 8;
		u32 pcie_linkdown_enable      : 1;
		u32 rsv_17                    : 7;
		u32 WAKE_N                    : 1;
		u32 rsv_25                    : 6;
		u32 DISABLE_HW_STRAP          : 1;
	} bits;
	u32 raw;
};

union atr_pcie_win0_atr_param_src_addr_lsb {
	struct {
		u32 ATR_IMPL                  : 1;
		u32 ATR_SIZE                  : 6;
		u32 rsv_7                     : 5;
		u32 SRC_ADDR_LSB              : 20;
	} bits;
	u32 raw;
};

union atr_pcie_win0_trsl_addr_lsb {
	struct {
		u32 SRC_BAR                   : 4;
		u32 SRC_FUNC                  : 5;
		u32 rsv_9                     : 3;
		u32 TRSL_ADDR_LSB             : 20;
	} bits;
	u32 raw;
};

union atr_pcie_win0_trsl_param {
	struct {
		u32 TRSL_ID                   : 4;
		u32 rsv_4                     : 12;
		u32 TRSF_PARAM                : 12;
		u32 rsv_28                    : 4;
	} bits;
	u32 raw;
};

union pcie_low_pwr_ctrl {
	struct {
		u32 dis_lowpwr_mask           : 4;
		u32 rsv_4                     : 4;
		u32 force_dis_lowpwr          : 4;
		u32 rsv_12                    : 20;
	} bits;
	u32 raw;
};

/* PCIE_MAC_IREG Grouping Definitions */
/* PCIE_MAC_IREG Register Definition */

#define IREG_BASE(mtk_dev) ((mtk_dev)->base_addr.pcie_mac_ireg_base)

#define PCIE_SW_TRIG_INT			0x00BC
#define PCIE_LTSSM_STATUS			0x0150
#define ISTATUS_LOCAL				0x0184
#define INT_EN_HST				0x0188
#define ISTAT_HST				0x018C
#define PCIE_LOW_POWER_CTRL			0x0194
#define ISTAT_HST_CTRL				0x01AC
#define INT_EN_HST_SET				0x01F0
#define INT_EN_HST_CLR				0x01F4
#define PCIE_DMA_DUMMY_0			0x01F8
#define PCIE_MISC_CTRL				0x0348
#define PCIE_DUMMY_0				0x03C0
#define SW_TRIG_INTR_SET			0x03C8
#define SW_TRIG_INTR_CLR			0x03CC
#define PCIE_CFG_MSIX				0x03EC
#define ATR_PCIE_WIN0_T0_ATR_PARAM_SRC_ADDR_LSB	0x0600
#define ATR_PCIE_WIN0_T0_SRC_ADDR_MSB		0x0604
#define ATR_PCIE_WIN0_T0_TRSL_ADDR_LSB		0x0608
#define ATR_PCIE_WIN0_T0_TRSL_ADDR_MSB		0x060C
#define ATR_PCIE_WIN0_T0_TRSL_PARAM		0x0610
#define PCIE_DEBUG_DUMMY_0			0x0D00
#define PCIE_DEBUG_DUMMY_1			0x0D04
#define PCIE_DEBUG_DUMMY_2			0x0D08
#define PCIE_DEBUG_DUMMY_3			0x0D0C
#define PCIE_DEBUG_DUMMY_4			0x0D10
#define PCIE_DEBUG_DUMMY_5			0x0D14
#define PCIE_DEBUG_DUMMY_6			0x0D18
#define PCIE_DEBUG_DUMMY_7			0x0D1C
#define PCIE_RESOURCE_STATUS			0x0D28
#define DIS_ASPM_LOWPWR_SET_0			0x0E50
#define DIS_ASPM_LOWPWR_CLR_0			0x0E54
#define DIS_ASPM_LOWPWR_SET_1			0x0E58
#define DIS_ASPM_LOWPWR_CLR_1			0x0E5C
#define DIS_ASPM_LOWPWR_STS_0			0x0E60
#define DIS_ASPM_LOWPWR_STS_1			0x0E64
#define MSIX_SW_TRIG_SET_GRP0_0			0x0E80
#define MSIX_ISTAT_HST_GRP0_0			0x0F00
#define IMASK_HOST_MSIX_SET_GRP0_0		0x3000
#define IMASK_HOST_MSIX_CLR_GRP0_0		0x3080
#define IMASK_HOST_MSIX_GRP0_0			0x3100

#define ISTAT_HST_FLD_A_ATR_EVT					reg_fld(4, 16)
#define ISTAT_HST_FLD_P_ATR_EVT					reg_fld(4, 20)
#define INT_EN_HST_FLD_A_ATR_EVT_EN				reg_fld(4, 16)
#define INT_EN_HST_FLD_P_ATR_EVT_EN				reg_fld(4, 20)

#define ISTAT_HST_CTRL_DIS_FSET(reg32, val)  \
	reg_fld_set(reg_fld(1, 0), (reg32), (val))
#define INT_EN_HST_CLR_FSET(reg32, val) \
	reg_fld_set(reg_fld(32, 0), (reg32), (val))
#define ISTAT_HST_A_ATR_EVT_FGET(reg32)             \
	reg_fld_get(reg_fld(4, 16), (reg32))
#define ISTAT_HST_A_ATR_EVT_FSET(reg32, val)      \
	reg_fld_set(reg_fld(4, 16), (reg32), (val))
#define ISTAT_HST_P_ATR_EVT_FGET(reg32)          \
	reg_fld_get(reg_fld(4, 20), (reg32))
#define INT_EN_HST_FSET(reg32, val) \
	reg_fld_set(reg_fld(32, 0), (reg32), (val))
#define ISTAT_HST_P_ATR_EVT_FSET(reg32, val)             \
	reg_fld_set(reg_fld(4, 20), (reg32), (val))
#define ISTAT_MHCCIF_INT_FSET(reg32, val)      \
	reg_fld_set(reg_fld(1, 28), (reg32), (val))
#define PCIE_CFG_MSIX_FSET(reg32, val)     \
	reg_fld_set(reg_fld(32, 0), (reg32), (val))
#define PCIE_CFG_PEXTP_MAC_SLEEP_FSET(reg32, val)    \
	reg_fld_set(reg_fld(1, 7), (reg32), (val))

#define L1_DISABLE_BIT(i)				((i) * 4 + 1)
#define L1_1_DISABLE_BIT(i)				((i) * 4 + 2)
#define L1_2_DISABLE_BIT(i)				((i) * 4 + 3)

#endif /* __PCIE_MAC_IREG_REGS_H__ */
