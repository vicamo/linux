/* SPDX-License-Identifier: GPL-2.0
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __PCIE_MAC_IREG_REGS_H__
#define __PCIE_MAC_IREG_REGS_H__

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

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

union int_en_hst {
	struct {
		u32 DMA_END_EN			: 8;
		u32 DMA_ERROR_EN		: 8;
		u32 A_ATR_EVT_EN		: 4;
		u32 P_ATR_EVT_EN		: 4;
		u32 DPMAIF_INT_EN		: 1;
		u32 CLDMA0_INT_EN		: 1;
		u32 CLDMA1_INT_EN		: 1;
		u32 CLDMA2_INT_EN		: 1;
		u32 MHCCIF_INT_EN		: 1;
		u32 DPMAIF2_INT_EN		: 1;
		u32 SAP_RGU_INT_EN		: 1;
		u32 CLDMA3_INT_EN		: 1;
	} bits;
	u32 raw;
};

union istat_hst {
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

typedef volatile struct {
	u32				rsv_0000[47];	         // 0000...00B8
	u32				PCIE_SW_TRIG_INT;        // 00BC
	u32				rsv_00C0[36];	         // 00C0...014C
	union pcie_ltssm_status		PCIE_LTSSM_STATUS;       // 0150
	u32				rsv_0154[12];            // 0154...0180
	union istatus_local		ISTATUS_LOCAL;           // 0184
	union int_en_hst		INT_EN_HST;		 // 0188
	union istat_hst			ISTAT_HST;		 // 018C
	u32				rsv_0190;	         // 0190
	union pcie_low_pwr_ctrl		PCIE_LOW_POWER_CTRL;     // 0194
	u32				rsv_0198[5];             // 0198...01A8
	union istat_hst_ctrl		ISTAT_HST_CTRL;		 // 01AC
	u32				rsv_01B0[16];	         // 01B0..01EC
	u32				INT_EN_HST_SET;		 // 01F0
	u32				INT_EN_HST_CLR;		 // 01F4
	u32				PCIE_DMA_DUMMY_0;        // 01F8
	u32				rsv_01FC[83];	         // 01FC...0344
	union pcie_misc_ctrl		PCIE_MISC_CTRL;          // 0348
	u32				rsv_034C[29];            // 034C...03BC
	u32				PCIE_DUMMY_0;            // 03C0
	u32				rsv_03C4;                // 03C4
	u32				SW_TRIG_INTR_SET;        // 03C8
	u32				SW_TRIG_INTR_CLR;        // 03CC
	u32				rsv_03D0[7];             // 03D0...03E8
	u32				PCIE_CFG_MSIX;           // 03EC
	u32				rsv_03F0[132];           // 03F0...05FC

	// 0600
	union atr_pcie_win0_atr_param_src_addr_lsb	ATR_PCIE_WIN0_T0_ATR_PARAM_SRC_ADDR_LSB;
	u32	ATR_PCIE_WIN0_T0_SRC_ADDR_MSB;			 // 0604

	// 0608
	union atr_pcie_win0_trsl_addr_lsb	ATR_PCIE_WIN0_T0_TRSL_ADDR_LSB;
	u32	ATR_PCIE_WIN0_T0_TRSL_ADDR_MSB;			 // 060C

	// 0610
	union atr_pcie_win0_trsl_param	ATR_PCIE_WIN0_T0_TRSL_PARAM;
	u32				rsv_0614[443];           // 0614...0CFC
	u32				PCIE_DEBUG_DUMMY_0;      // 0D00
	u32				PCIE_DEBUG_DUMMY_1;      // 0D04
	u32				PCIE_DEBUG_DUMMY_2;      // 0D08
	u32				PCIE_DEBUG_DUMMY_3;      // 0D0C
	u32				PCIE_DEBUG_DUMMY_4;      // 0D10
	u32				PCIE_DEBUG_DUMMY_5;      // 0D14
	u32				PCIE_DEBUG_DUMMY_6;      // 0D18
	u32				PCIE_DEBUG_DUMMY_7;      // 0D1C
	u32				rsv_0D20[2];             // 0D20...0D24
	u32				PCIE_RESOURCE_STATUS;    // 0D28
	u32				rsv_0D2C[73];	         // 0D2C...0E4C
	u32				DIS_ASPM_LOWPWR_SET_0;   // 0E50
	u32				DIS_ASPM_LOWPWR_CLR_0;   // 0E54
	u32				DIS_ASPM_LOWPWR_SET_1;   // 0E58
	u32				DIS_ASPM_LOWPWR_CLR_1;   // 0E5C
	u32				DIS_ASPM_LOWPWR_STS_0;   // 0E60
	u32				DIS_ASPM_LOWPWR_STS_1;   // 0E64
	u32				rsv_0E68[6];             // 0E68..0E7C
	u32				MSIX_SW_TRIG_SET_GRP0_0; // 0E80
	u32				rsv_0E84[31];            // 0E84...0EFC
	u32				MSIX_ISTAT_HST_GRP0_0;	 // 0F00
	u32				rsv_0F04[2111];          // 0F04...2FFC
	u32				IMASK_HOST_MSIX_SET_GRP0_0; // 3000
	u32				rsv_3004[31];            // 3004...307C
	u32				IMASK_HOST_MSIX_CLR_GRP0_0;// 3080
	u32				rsv_3084[31];	         // 3084...30FC
	u32				IMASK_HOST_MSIX_GRP0_0;	 // 3100
} PCIE_MAC_IREG_REGS, *PPCIE_MAC_IREG_REGS;

/* PCIE_MAC_IREG Enum Definitions */
/* PCIE_MAC_IREG C Macro Definitions */

#define MTK_PCIE_SW_TRIG_INT(BASE)              \
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->PCIE_SW_TRIG_INT) // 00BC
#define MTK_PCIE_LTSSM_STATUS(BASE)                \
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->PCIE_LTSSM_STATUS) // 0150
#define MTK_ISTATUS_LOCAL(BASE)                    \
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->ISTATUS_LOCAL) // 0184
#define MTK_INT_EN_HST(BASE)               \
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->INT_EN_HST) // 0188
#define MTK_ISTAT_HST(BASE)                     \
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->ISTAT_HST) // 018C
#define MTK_PCIE_LOW_POWER_CTRL(BASE)      \
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->PCIE_LOW_POWER_CTRL) // 0194
#define MTK_ISTAT_HST_CTRL(BASE)            \
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->ISTAT_HST_CTRL) // 01AC
#define MTK_INT_EN_HST_SET(BASE)          \
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->INT_EN_HST_SET) // 01F0
#define MTK_INT_EN_HST_CLR(BASE)         \
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->INT_EN_HST_CLR) // 01F4
#define MTK_PCIE_DMA_DUMMY_0(BASE)            \
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->PCIE_DMA_DUMMY_0) // 01F8
#define MTK_PCIE_MISC_CTRL(BASE)                \
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->PCIE_MISC_CTRL) // 0348

#define MTK_PCIE_DUMMY_0(BASE)                  \
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->PCIE_DUMMY_0) // 03C0
#define MTK_SW_TRIG_INTR_SET(BASE)            \
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->SW_TRIG_INTR_SET) // 03C8
#define MTK_SW_TRIG_INTR_CLR(BASE)           \
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->SW_TRIG_INTR_CLR) // 03CC
#define MTK_PCIE_CFG_MSIX(BASE)                  \
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->PCIE_CFG_MSIX) // 03EC
#define MTK_PCIE_ATR_WIN0_T0_ATR_PARAM_SRC_ADDR_LSB(BASE)     \
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->\
	ATR_PCIE_WIN0_T0_ATR_PARAM_SRC_ADDR_LSB) // 0600
// 0604
#define MTK_PCIE_ATR_WIN0_T0_SRC_ADDR_MSB(BASE)       \
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->ATR_PCIE_WIN0_T0_SRC_ADDR_MSB)
// 0608
#define MTK_PCIE_ATR_WIN0_T0_TRSL_ADDR_LSB(BASE)    \
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->ATR_PCIE_WIN0_T0_TRSL_ADDR_LSB)
// 060C
#define MTK_PCIE_ATR_WIN0_T0_TRSL_ADDR_MSB(BASE)   \
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->ATR_PCIE_WIN0_T0_TRSL_ADDR_MSB)
// 0610
#define MTK_PCIE_ATR_WIN0_T0_TRSL_PARAM(BASE)    \
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->ATR_PCIE_WIN0_T0_TRSL_PARAM)
#define MTK_PCIE_DBG_DUMMY_0(BASE)                      \
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->PCIE_DEBUG_DUMMY_0) // 0D00
#define MTK_DIS_ASPM_LOWPWR_SET_0(BASE)            \
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->DIS_ASPM_LOWPWR_SET_0) // 0E50
#define MTK_DIS_ASPM_LOWPWR_CLR_0(BASE)            \
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->DIS_ASPM_LOWPWR_CLR_0) // 0E54
#define MTK_DIS_ASPM_LOWPWR_SET_1(BASE)            \
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->DIS_ASPM_LOWPWR_SET_1) // 0E58
#define MTK_DIS_ASPM_LOWPWR_CLR_1(BASE)           \
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->DIS_ASPM_LOWPWR_CLR_1) // 0E5C
#define MTK_DIS_ASPM_LOWPWR_STS_0(BASE)           \
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->DIS_ASPM_LOWPWR_STS_0) // 0E58
#define MTK_DIS_ASPM_LOWPWR_STS_1(BASE)            \
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->DIS_ASPM_LOWPWR_STS_1) // 0E5C

#define MTK_MSIX_SW_TRIG_SET_GRP0_0(BASE)                \
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->MSIX_SW_TRIG_SET_GRP0_0) // 0E80
#define MTK_MSIX_ISTAT_HST_GRP0_0(BASE)               \
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->MSIX_ISTAT_HST_GRP0_0) // 0F00
// 3000
#define MTK_IMASK_HOST_MSIX_SET_GRP0_0(BASE)            \
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->IMASK_HOST_MSIX_SET_GRP0_0)
// 3080
#define MTK_IMASK_HOST_MSIX_CLR_GRP0_0(BASE)           \
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->IMASK_HOST_MSIX_CLR_GRP0_0)
#define MTK_IMASK_HOST_MSIX_GRP0_0(BASE)                   \
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->IMASK_HOST_MSIX_GRP0_0) // 3100

#define MTK_REG_BASE_ATR_PCIE_WIN0_T0_ATR_PARAM_SRC_ADDR_LSB(BASE) \
	(&((PPCIE_MAC_IREG_REGS)BASE)->ATR_PCIE_WIN0_T0_ATR_PARAM_SRC_ADDR_LSB)
#define MTK_REG_BASE_ATR_PCIE_WIN0_T0_SRC_ADDR_MSB(BASE)        \
	(&((PPCIE_MAC_IREG_REGS)BASE)->ATR_PCIE_WIN0_T0_SRC_ADDR_MSB)
#define MTK_REG_BASE_ATR_PCIE_WIN0_T0_TRSL_ADDR_LSB(BASE)       \
	(&((PPCIE_MAC_IREG_REGS)BASE)->ATR_PCIE_WIN0_T0_TRSL_ADDR_LSB)
#define MTK_REG_BASE_ATR_PCIE_WIN0_T0_TRSL_ADDR_MSB(BASE)      \
	(&((PPCIE_MAC_IREG_REGS)BASE)->ATR_PCIE_WIN0_T0_TRSL_ADDR_MSB)
#define MTK_REG_BASE_ATR_PCIE_WIN0_T0_TRSL_PARAM(BASE)        \
	(&((PPCIE_MAC_IREG_REGS)BASE)->ATR_PCIE_WIN0_T0_TRSL_PARAM)

#define MTK_REG_BASE_PCIE_DBG_0(BASE)		\
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->PCIE_DEBUG_DUMMY_0)
#define MTK_REG_BASE_PCIE_DBG_1(BASE)		\
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->PCIE_DEBUG_DUMMY_1)
#define MTK_REG_BASE_PCIE_DBG_2(BASE)		\
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->PCIE_DEBUG_DUMMY_2)
//0D0C, used for PCIE Low power resume state querying
#define MTK_REG_BASE_PCIE_DBG_3(BASE)		\
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->PCIE_DEBUG_DUMMY_3)
#define MTK_REG_BASE_PCIE_DBG_4(BASE)		\
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->PCIE_DEBUG_DUMMY_4)
#define MTK_REG_BASE_PCIE_DBG_5(BASE)		\
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->PCIE_DEBUG_DUMMY_5)
#define MTK_REG_BASE_PCIE_DBG_6(BASE)		\
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->PCIE_DEBUG_DUMMY_6)
#define MTK_REG_BASE_PCIE_DBG_7(BASE)		\
	(&((PPCIE_MAC_IREG_REGS)BASE)->PCIE_DEBUG_DUMMY_7)
#define MTK_REG_BASE_PCIE_RESOURCE_STATUS(BASE)		\
	INREG32(&((PPCIE_MAC_IREG_REGS)BASE)->PCIE_RESOURCE_STATUS)

#define ISTATUS_LOCAL_FLD_PM_EVT				REG_FLD(1, 30)
#define ISTAT_HST_CTRL_FLD_ISTAT_HST_DIS			REG_FLD(1, 0)
#define INT_EN_HST_CLR_FLD_HOST_INT_EN_CLR			REG_FLD(32, 0)
#define ISTAT_HST_FLD_A_ATR_EVT					REG_FLD(4, 16)
#define ISTAT_HST_FLD_P_ATR_EVT					REG_FLD(4, 20)
#define INT_EN_HST_FLD_A_ATR_EVT_EN				REG_FLD(4, 16)
#define INT_EN_HST_FLD_P_ATR_EVT_EN				REG_FLD(4, 20)
#define INT_EN_HST_SET_FLD_HOST_INT_EN_SET			REG_FLD(32, 0)
#define INT_EN_HST_FLD_HOST_INT_ENABLE				REG_FLD(32, 0)
#define ISTAT_HST_FLD_ALL					REG_FLD(32, 0)
#define ISTAT_HST_FLD_MHCCIF_INT				REG_FLD(1, 28)
#define PCIE_LOW_POWER_CTRL_FLD_force_dis_lowpwr		REG_FLD(4, 8)
#define IMASK_HOST_MSIX_GRP0_0_FLD_imask_host_msix_clr		REG_FLD(32, 0)
#define IMASK_HOST_MSIX_SET_GRP0_0_FLD_imask_host_msix_set	REG_FLD(32, 0)
#define PCIE_CFG_MSIX_FLD_cfg_msix_ctrl				REG_FLD(32, 0)

#define ISTATUS_LOCAL_GET_PM_EVT(reg32)               \
	REG_FLD_GET(ISTATUS_LOCAL_FLD_PM_EVT, (reg32))
#define ISTAT_HST_CTRL_SET_ISTAT_HST_DIS(reg32, val)  \
	REG_FLD_SET(ISTAT_HST_CTRL_FLD_ISTAT_HST_DIS, (reg32), (val))
#define INT_EN_HST_CLR_SET_HST_INT_EN_CLR(reg32, val) \
	REG_FLD_SET(INT_EN_HST_CLR_FLD_HOST_INT_EN_CLR, (reg32), (val))
#define ISTAT_HST_GET_A_ATR_EVT(reg32)             \
	REG_FLD_GET(ISTAT_HST_FLD_A_ATR_EVT, (reg32))
#define ISTAT_HST_SET_A_ATR_EVT(reg32, val)      \
	REG_FLD_SET(ISTAT_HST_FLD_A_ATR_EVT, (reg32), (val))
#define ISTAT_HST_GET_P_ATR_EVT(reg32)          \
	REG_FLD_GET(ISTAT_HST_FLD_P_ATR_EVT, (reg32))
#define INT_EN_HST_SET_HST_INT_EN_SET(reg32, val) \
	REG_FLD_SET(INT_EN_HST_SET_FLD_HOST_INT_EN_SET, (reg32), (val))
#define ISTAT_HST_SET_P_ATR_EVT(reg32, val)             \
	REG_FLD_SET(ISTAT_HST_FLD_P_ATR_EVT, (reg32), (val))
#define INT_EN_HST_SET_HOST_INT_ENABLE(reg32, val)  \
	REG_FLD_SET(INT_EN_HST_FLD_HOST_INT_ENABLE, (reg32), (val))
#define ISTAT_HST_SET_INT_ALL(reg32, val)             \
	REG_FLD_SET(ISTAT_HST_FLD_ALL, (reg32), (val))
#define ISTAT_HST_SET_MHCCIF_INT(reg32, val)      \
	REG_FLD_SET(ISTAT_HST_FLD_MHCCIF_INT, (reg32), (val))
#define PCIE_LOW_POWER_CTRL_SET_force_dis_lowpwr(reg32, val) \
	REG_FLD_SET(PCIE_LOW_POWER_CTRL_FLD_force_dis_lowpwr, (reg32), (val))
#define PCIE_LOW_POWER_CTRL_GET_force_dis_lowpwr(reg32)     \
	REG_FLD_GET(PCIE_LOW_POWER_CTRL_FLD_force_dis_lowpwr, (reg32))
#define IMASK_HOST_MSIX_GRP0_0_SET_imask_host_msix_clr(reg32, val) \
	REG_FLD_SET(\
	IMASK_HOST_MSIX_GRP0_0_FLD_imask_host_msix_clr, (reg32), (val))
#define IMASK_HOST_MSIX_SET_GRP0_0_SET_imask_host_msix_set(reg32, val) \
	REG_FLD_SET(\
	IMASK_HOST_MSIX_SET_GRP0_0_FLD_imask_host_msix_set, (reg32), (val))
#define PCIE_CFG_MSIX_SET_cfg_msix_ctrl(reg32, val)     \
	REG_FLD_SET(PCIE_CFG_MSIX_FLD_cfg_msix_ctrl, (reg32), (val))
#define PCIE_CFG_SET_PEXTP_MAC_SLEEP(reg32, val)    \
	REG_FLD_SET(REG_FLD(1, 7), (reg32), (val))

#define PCIE_L0_DISABLE_BIT(i)					((i) * 4)
#define PCIE_L1_DISABLE_BIT(i)					((i) * 4 + 1)
#define PCIE_L1_1_DISABLE_BIT(i)				((i) * 4 + 2)
#define PCIE_L1_2_DISABLE_BIT(i)				((i) * 4 + 3)

#define PCIE_CFG_SET_L_STATES_DIS(BASE, val)   \
	REG_SET(MTK_DIS_ASPM_LOWPWR_SET_0(BASE), (val))
#define PCIE_CFG_CLR_L_STATES_DIS(BASE, val)    \
	REG_SET(MTK_DIS_ASPM_LOWPWR_CLR_0(BASE), (val))

#define PCIE_READ_RESOURCE_STATUS(BASE)     \
	MTK_REG_BASE_PCIE_RESOURCE_STATUS(BASE)

#ifdef __cplusplus
}
#endif

#endif // __PCIE_MAC_IREG_REGS_H__
