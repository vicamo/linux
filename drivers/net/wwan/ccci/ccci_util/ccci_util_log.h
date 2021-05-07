/* SPDX-License-Identifier: GPL-2.0
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __CCCI_UTIL_LOG_H__
#define __CCCI_UTIL_LOG_H__

/* --------------------------- */
/* runtime debug level control */
/* --------------------------- */
/* No MD id message part */

int ccci_dump_write(int md_id, int buf_type,
		    unsigned int flag, const char *fmt, ...);

#endif /*__CCCI_UTIL_LOG_H__ */
