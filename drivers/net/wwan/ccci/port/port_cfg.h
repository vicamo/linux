/* SPDX-License-Identifier: GPL-2.0
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __PORT_CFG_H__
#define __PORT_CFG_H__
#include "port_t.h"
#include "ccci_port.h"

/* port ops mapping */
extern struct port_ops char_port_ops;
extern struct port_ops poller_port_ops;
extern struct port_ops ctl_port_ops;
extern struct port_ops tty_port_ops;

int port_get_cfg(int md_id, struct port_t **ports,
		 enum port_cfg_id cfg_id);

#endif /* __PORT_CFG_H__ */
