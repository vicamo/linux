// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#include <linux/slab.h>
#include <linux/string.h>

#include "ccci_fsm_internal.h"

#define MD_HS1_FAIL_DUMP_SIZE	2048

struct mdee_dumper_v3 {
	unsigned char ex_core_num;
	/* request by modem, change to 2k: include EX_PL_LOG_T */
	unsigned char ex_pl_info[MD_HS1_FAIL_DUMP_SIZE];
};

static void mdee_dumper_v3_set_ee_pkg(struct ccci_fsm_ee *mdee, char *data, int len)
{
	struct mdee_dumper_v3 *dumper = mdee->dumper_obj;
	int cpy_len = len > MD_HS1_FAIL_DUMP_SIZE ? MD_HS1_FAIL_DUMP_SIZE : len;

	memcpy(dumper->ex_pl_info, data, cpy_len);
}

static struct md_ee_ops mdee_ops_v3 = {
	.set_ee_pkg = &mdee_dumper_v3_set_ee_pkg,
};

int mdee_dumper_v3_alloc(struct ccci_fsm_ee *mdee)
{
	struct mdee_dumper_v3 *dumper;

	/* Allocate port_proxy obj and set all member zero */
	dumper = kzalloc(sizeof(*dumper), GFP_KERNEL);
	if (!dumper) {
		MTK_ERR_LOG(FSM, "failed to alloc mdee_parser_v3\n");
		return -1;
	}
	mdee->dumper_obj = dumper;
	mdee->ops = &mdee_ops_v3;
	return 0;
}

int mdee_dumper_v3_free(struct ccci_fsm_ee *mdee)
{
	if (mdee->dumper_obj) {
		kfree_sensitive(mdee->dumper_obj);
		mdee->dumper_obj = NULL;
		mdee->ops = NULL;
	}
	return 0;
}
