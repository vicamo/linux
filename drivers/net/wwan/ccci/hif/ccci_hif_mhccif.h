/* SPDX-License-Identifier: GPL-2.0
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __MODEM_MHCCIF_H__
#define __MODEM_MHCCIF_H__

#include "../ccci_core/ccci_config.h"
#include "../ccci_core/ccci_core.h"
#include "../ccci_core/ccci_modem.h"
#include "ccci_hif_internal.h"

struct md_mhccif_ctrl {
	unsigned char md_id;
	unsigned char hif_id;
	atomic_t wakeup_src;
	struct ccci_hif_ops *ops;
	void *hif_hw_info;
};

#define RINGQ_EXP_BASE (0)
/* AP to MD exception interrupt id */
#define H2D_EXCEPTION_ACK        (RINGQ_EXP_BASE + 1)
#define H2D_EXCEPTION_CLEARQ_ACK (RINGQ_EXP_BASE + 2)
/* MD to AP exception interrupt id */
#define D2H_EXCEPTION_INIT        (RINGQ_EXP_BASE + 1)
#define D2H_EXCEPTION_INIT_DONE   (RINGQ_EXP_BASE + 2)
#define D2H_EXCEPTION_CLEARQ_DONE (RINGQ_EXP_BASE + 3)
#define D2H_EXCEPTION_ALLQ_RESET  (RINGQ_EXP_BASE + 4)

int ccci_mhccif_hif_init(unsigned char md_id, unsigned char hif_id);
int ccci_mhccif_hif_exit(unsigned char md_id, unsigned char hif_id);
void *ccci_mhccif_get_hw_info(unsigned char md_id,
			      unsigned int hif_id, struct mtk_pci_dev *dev_ptr);
int ccci_mhccif_ex_handshake(unsigned char md_id,
			     unsigned char hif_id, enum hif_ex_stage stage);
unsigned int ccci_mhccif_get_int_id(unsigned char md_id,
				    unsigned char hif_id);

#endif
