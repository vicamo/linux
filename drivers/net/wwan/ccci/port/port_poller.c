// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#include "../ccci_core/ccci_debug.h"
#include "../fsm/ccci_fsm.h"
#include "../mtk_util_log.h"
#include "port_t.h"

#define MAX_QUEUE_LENGTH 16

static void status_msg_handler(struct port_t *port, struct sk_buff *skb)
{
	int ret;

	ret = ccci_fsm_recv_status_packet(port->md_id, skb);
	if (ret)
		MTK_PR_ERR(PORT, "%s status poller gotten error: %d\n", port->name, ret);
}

static int port_poller_init(struct port_t *port)
{
	MTK_PR_DBG(PORT, "kernel port %s is initializing\n", port->name);
	port->rx_length_th = MAX_QUEUE_LENGTH;
	port->skb_from_pool = 1;
	port->skb_handler = &status_msg_handler;
	return 0;
}

struct port_ops poller_port_ops = {
	.init = &port_poller_init,
	.recv_skb = &port_recv_skb,
};
