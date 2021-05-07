/* SPDX-License-Identifier: GPL-2.0
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __CCCI_DRIVER_DPMAIF_H__
#define __CCCI_DRIVER_DPMAIF_H__

#include "ccci_driver.h"
#include "../../ccci_core/dpmaif_hif_platform.h"

/* DPMAIF HW interrupt type, it's a bitmask value */
enum dpmaif_hw_intr_type {
	DPF_INTR_INVALID_MIN = 0,

	/* uplink part */
	DPF_INTR_UL_DONE,
	DPF_INTR_UL_DRB_EMPTY,
	DPF_INTR_UL_MD_NOTREADY,
	DPF_INTR_UL_MD_PWR_NOTREADY,
	DPF_INTR_UL_LEN_ERR,

	/* downlink part */
	DPF_INTR_DL_DONE,
	DPF_INTR_DL_SKB_LEN_ERR,
	DPF_INTR_DL_BATCNT_LEN_ERR,
	DPF_INTR_DL_PITCNT_LEN_ERR,
	DPF_INTR_DL_PKT_EMPTY_SET,
	DPF_INTR_DL_FRG_EMPTY_SET,
	DPF_INTR_DL_MTU_ERR,
	DPF_INTR_DL_FRGCNT_LEN_ERR,

	DPF_INTR_INVALID_MAX = DPF_INTR_DL_FRGCNT_LEN_ERR + 1
};

#define DPF_RX_QNO_DFT		(0)

/* DPMAIF HW notification type */
enum dpmaif_hw_notify_type {
	DPF_NOTIFY_INVALID_MIN = 0,

	/* uplink part */
	DPF_NOTIFY_UL_ENABLE_INTR,

	/* downlink part */
	DPF_NOTIFY_DL_ENABLE_INTR,
	DPF_NOTIFY_DL_ADD_PKT_BAT_CNT,
	DPF_NOTIFY_DL_ADD_FRG_BAT_CNT,
	DPF_NOTIFY_DL_ADD_PIT_RMN_CNT,

	/* others */
	DPF_NOTIFY_CLEAR_IP_BUSY,

	DPF_NOTIFY_INVALID_MAX = DPF_NOTIFY_CLEAR_IP_BUSY
};

/* DPMAIF HW notification */
#define DPF_NOTIFY_TYPE_COUNT\
	((DPF_NOTIFY_INVALID_MAX) - (DPF_NOTIFY_INVALID_MIN) - 1)

#endif
