/* SPDX-License-Identifier: GPL-2.0
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

unsigned int get_modem_is_enabled(int md_id);
int ccci_util_init(void);
void ccci_util_exit(void);
void ccci_log_rel(void);
void ccci_log_init(void);
