/* SPDX-License-Identifier: GPL-2.0
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __CCCI_FSM_H__
#define __CCCI_FSM_H__

#include <linux/types.h>

#include "../ccci_core/ccci_common.h"

enum md_irq_type {
	MD_IRQ_WDT,
	MD_IRQ_CCIF_EX,
	MD_IRQ_PORT_ENUM,
};

struct fsm_notifier_block {
	struct list_head entry;
	int (*notifier_fn)(enum MD_STATE state, void *data);
	void *data;
};

int ccci_fsm_init(int md_id);
int ccci_fsm_reset(int md_id);
int ccci_fsm_uninit(int md_id);
int ccci_fsm_recv_control_packet(int md_id, unsigned int ctrl_msg_id, struct sk_buff *skb);
int ccci_fsm_recv_status_packet(int md_id, struct sk_buff *skb);
int ccci_fsm_recv_md_interrupt(int md_id, enum md_irq_type type);
enum MD_STATE ccci_fsm_get_md_state(int md_id);
unsigned int ccci_fsm_get_current_state(int md_id);
int fsm_notifier_register(int md_id, struct fsm_notifier_block *notifier);
int fsm_notifier_unregister(int md_id, struct fsm_notifier_block *notifier);

#endif /* __CCCI_FSM_H__ */
