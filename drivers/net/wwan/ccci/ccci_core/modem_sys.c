// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#include <linux/err.h>
#include <linux/slab.h>
#include <linux/string.h>

#include "ccci_bm.h"
#include "ccci_config.h"
#include "ccci_core.h"
#include "modem_sys.h"
#include "ccci_common.h"
#include "ccci_fsm.h"
#include "ccci_port.h"

#define TAG "md"

struct ccci_modem *modem_sys[MAX_MD_NUM];

void ccci_md_reset(struct ccci_modem *md)
{
	if (!md) {
		MTK_ERR_LOG(TAG,
			    "Invalid arguments\n");
		return;
	}

	md->per_md_data.is_in_ee_dump = 0;
	md->is_force_asserted = 0;
	md->per_md_data.md_dbg_dump_flag = MD_DBG_DUMP_AP_REG;
	md->md_init_finish = 0;
}

/* setup function is only for data structure initialization */
struct ccci_modem *ccci_md_alloc(int private_size)
{
	struct ccci_modem *md = kzalloc(sizeof(*md), GFP_KERNEL);

	if (!md) {
		MTK_ERR_LOG(TAG,
			    "fail to allocate memory for modem structure\n");
		goto out;
	}
	if (private_size > 0)
		md->private_data = kzalloc(private_size, GFP_KERNEL);
	else
		md->private_data = NULL;

	md->per_md_data.is_in_ee_dump = 0;
	md->is_force_asserted = 0;
	md->per_md_data.md_dbg_dump_flag = MD_DBG_DUMP_AP_REG;
	md->md_init_finish = 0;
	md->mem_layout.ccci_rt_smem_base = NULL;
 out:
	return md;
}

int ccci_md_register_reset(struct ccci_modem *md)
{
	modem_sys[md->index] = md;
	ccci_fsm_reset(md->index);

	return 0;
}

int ccci_md_register(struct ccci_modem *md)
{
	if (md->ops->init)
		md->ops->init(md);
	modem_sys[md->index] = md;
	ccci_sysfs_add_md(md->index, (void *)&md->kobj);
	ccci_fsm_init(md->index);

	return 0;
}

int ccci_md_unregister(struct ccci_modem *modem)
{
	MTK_INFO_LOG(TAG, "ccci port exit\n");
	ccci_port_uninit(modem->index);
	MTK_INFO_LOG(TAG, "ccci fsm exit\n");
	ccci_fsm_uninit(modem->index);
	MTK_INFO_LOG(TAG, "ccci sysfs exit\n");
	ccci_sysfs_remove_md(modem->index, (void *)&modem->kobj);
	if (modem->ops->uninit)
		modem->ops->uninit(modem);
	return 0;
}

int ccci_md_start(unsigned char md_id)
{
	struct ccci_modem *md = ccci_md_get_modem_by_id(md_id);
	int ret;

	if (md && md->ops->start) {
		ret = md->ops->start(md);
	} else {
		MTK_ERR_LOG(TAG, "Callback Fail,Pmd:%p\n", md);
		ret = -1;
	}

	return ret;
}

void ccci_md_dump_info(unsigned char md_id,
		       enum modem_dump_flag flag, void *buff, int length)
{
	struct ccci_modem *md = ccci_md_get_modem_by_id(md_id);

	if (md && md->ops->dump_info)
		md->ops->dump_info(md, flag, buff, length);
	else
		MTK_ERR_LOG(TAG, "Callback Fail,Pmd:%p\n", md);
}

void ccci_md_exception_handshake(unsigned char md_id, int timeout)
{
	struct ccci_modem *md = ccci_md_get_modem_by_id(md_id);

	if (md && md->ops->ee_handshake)
		md->ops->ee_handshake(md, timeout);
	else
		MTK_ERR_LOG(TAG, "Callback Fail,Pmd:%p\n", md);
}

void append_runtime_feature(char **p_rt_data,
			    struct ccci_runtime_feature *rt_feature, void *data)
{
	memcpy_toio(*p_rt_data, rt_feature,
		    sizeof(struct ccci_runtime_feature));
	*p_rt_data += sizeof(struct ccci_runtime_feature);
	if (data) {
		memcpy_toio(*p_rt_data, data, rt_feature->data_len);
		*p_rt_data += rt_feature->data_len;
	}
}

struct ccci_per_md *ccci_get_per_md_data(unsigned char md_id)
{
	struct ccci_modem *md = ccci_md_get_modem_by_id(md_id);

	if (md)
		return &md->per_md_data;
	else
		return NULL;
}
