/* SPDX-License-Identifier: GPL-2.0
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __PORT_TTY__
#define __PORT_TTY__
#include "../ccci_core/ccci_core.h"
#include "port_t.h"
#include "../ccci_tty/ccci_tty.h"

/* the ccci tty port base name */
#define CCCI_TTY_PORT_NAME_BASE "ttyC"

/* should ccci driver owner modify [tty port number]*/
#define TTY_PORT_NR (32)

/* provide by ccci tty driver */
extern struct tty_dev_ops tty_ops;

#endif	/*__PORT_RELAY__*/
