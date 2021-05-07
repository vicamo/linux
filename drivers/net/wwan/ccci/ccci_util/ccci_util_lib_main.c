// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */
#include "ccci_util_lib_sys.h"
#include "../ccci_core/ccci_common.h"
#include "ccci_util_lib_main.h"

/**************************************************************/
/* CCCI Feature option parsing entry                          */
/**************************************************************/
static unsigned int s_g_md_usage_case;

static void ccci_util_fo_init(void)
{
	s_g_md_usage_case |= (1 << MD_SYS1);
}

static void ccci_util_fo_uninit(void)
{
	s_g_md_usage_case = 0;
}

unsigned int get_modem_is_enabled(int md_id)
{
	return !!(s_g_md_usage_case & (1 << md_id));
}

int ccci_util_init(void)
{
	ccci_log_init();
	ccci_util_fo_init();
	ccci_common_sysfs_init();
	return 0;
}

void ccci_util_exit(void)
{
	ccci_common_sysfs_rel();
	ccci_util_fo_uninit();
	ccci_log_rel();
}
