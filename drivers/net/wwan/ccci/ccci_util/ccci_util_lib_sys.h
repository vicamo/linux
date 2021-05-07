/* SPDX-License-Identifier: GPL-2.0
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __CCCI_UTIL_LIB_SYS_H__
#define __CCCI_UTIL_LIB_SYS_H__

typedef int (*get_status_func_t)(int, char*, int);
typedef int (*boot_md_func_t)(int);

int ccci_sysfs_add_modem(int md_id, void *kobj,
			 void *ktype, get_status_func_t get_sta_func,
			 boot_md_func_t boot_func);
int ccci_sysfs_remove_modem(int md_id, void *kobj);
void ccci_common_sysfs_rel(void);
int ccci_common_sysfs_init(void);

int get_dump_buf_usage(char buf[], int size);
int brom_jp_bl_cmd_test(int argc, char **argv);
int fsm_state_test(int argc, char **argv);

#endif	/* __CCCI_UTIL_LIB_SYS_H__ */
