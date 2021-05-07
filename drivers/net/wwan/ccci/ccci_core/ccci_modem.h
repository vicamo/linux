/* SPDX-License-Identifier: GPL-2.0
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __CCCI_MODEM_H__
#define __CCCI_MODEM_H__

#include "ccci_common.h"

enum modem_dump_flag {
	DUMP_FLAG_CCIF = (1 << 0),
	/* tricky part, use argument length as queue index */
	DUMP_FLAG_CLDMA = (1 << 1),
	DUMP_FLAG_REG = (1 << 2),
	DUMP_FLAG_SMEM_EXP = (1 << 3),
	DUMP_FLAG_IMAGE = (1 << 4),
	DUMP_FLAG_LAYOUT = (1 << 5),
	DUMP_FLAG_QUEUE_0 = (1 << 6),
	DUMP_FLAG_QUEUE_0_1 = (1 << 7),
	DUMP_FLAG_CCIF_REG = (1 << 8),
	DUMP_FLAG_SMEM_MDSLP = (1 << 9),
	DUMP_FLAG_MD_WDT = (1 << 10),
	DUMP_FLAG_SMEM_CCISM = (1 << 11),
	DUMP_MD_BOOTUP_STATUS = (1 << 12),
	DUMP_FLAG_CTRL_IRQ_STATUS = (1 << 13),
	DUMP_FLAG_SMEM_CCB_CTRL = (1 << 14),
	DUMP_FLAG_SMEM_CCB_DATA = (1 << 15),
	DUMP_FLAG_PCCIF_REG = (1 << 16),
	DUMP_FLAG_CTRL_HIF = (1 << 17),
	DUMP_FLAG_DATA_HIF = (1 << 18),
	DUMP_FLAG_HIF = (1 << 19),
	DUMP_FLAG_DATA_IRQ_STATUS = (1 << 20),
	DUMP_FLAG_IRQ_STATUS = (1 << 21),
	DUMP_FLAG_SRAM = (1 << 22)
};

enum {
	MD_DBG_DUMP_INVALID = -1,
	/* AP side reg 0~15 */
	MD_DBG_DUMP_PCMON = 0,
	MD_DBG_DUMP_BUSREC,
	MD_DBG_DUMP_BUS,
	MD_DBG_DUMP_PLL,
	MD_DBG_DUMP_ECT,

	MD_DBG_DUMP_SMEM,
	/* md side reg 16~23 */
	MD_DBG_DUMP_TOPSM = 16,
	MD_DBG_DUMP_MDRGU,
	MD_DBG_DUMP_OST,
	/* misc */
	MD_DBG_DUMP_PORT = 24,
	/* bit map */
	MD_DBG_DUMP_AP_REG = 0xFFFF,
	MD_DBG_DUMP_ALL = 0x7FFFFFFF,
};

enum md_boot_mode {
	MD_BOOT_MODE_INVALID = 0,
	MD_BOOT_MODE_NORMAL,
	MD_BOOT_MODE_META,
	MD_BOOT_MODE_MAX,
};

enum {
	MD_CFG_MDLOG_MODE,
	MD_CFG_SBP_CODE,
	MD_CFG_DUMP_FLAG,
};

enum {
	AP_MD_HS_V2 = 2,
};

struct ccci_mem_layout {
	/* runtime data memory */
	unsigned char *ccci_rt_smem_base;
	unsigned int   ccci_rt_smem_size;
};

enum CCCI_RUNTIME_FEATURE_SUPPORT_TYPE {
	CCCI_FEATURE_NOT_EXIST = 0,
	CCCI_FEATURE_NOT_SUPPORT = 1,
	CCCI_FEATURE_MUST_SUPPORT = 2,
	CCCI_FEATURE_OPTIONAL_SUPPORT = 3,
	CCCI_FEATURE_SUPPORT_BACKWARD_COMPAT = 4,
};

enum MD_CCCI_RUNTIME_FEATURE_ID {
	RT_ID_MD_PORT_ENUM = 0,
	RT_ID_SAP_PORT_ENUM,
	RT_ID_MAX,
};

struct ccci_feature_support {
	u8 support_mask:4;
	u8 version:4;
};

#define FEATURE_COUNT 64
#define MD_FEATURE_QUERY_PATTERN 0x49434343
#define AP_FEATURE_QUERY_PATTERN 0x43434349
#define CCCI_AP_RUNTIME_RESERVED_SIZE 120
#define CCCI_MD_RUNTIME_RESERVED_SIZE 152

enum hif_ex_stage {
	HIF_EX_INIT = 0,	/* interrupt */
	HIF_EX_ACK,		/* AP->MD */
	HIF_EX_INIT_DONE,	/* polling */
	HIF_EX_CLEARQ_DONE,	/* interrupt */
	HIF_EX_CLEARQ_ACK,	/* AP->MD */
	HIF_EX_ALLQ_RESET,	/* polling */
};

struct ccci_runtime_feature {
	u8 feature_id;	/* for debug only */
	struct ccci_feature_support support_info;
	u8 reserved[2];
	u32 data_len;
	u8 data[0];
};

/* per modem data */
struct ccci_per_md {
	unsigned int md_capability;
	unsigned int md_dbg_dump_flag;
	enum md_boot_mode md_boot_mode;
	unsigned int is_in_ee_dump;
	unsigned long long latest_isr_time;
};

/* external interface */
struct ccci_per_md *ccci_get_per_md_data(unsigned char md_id);
static inline int ccci_md_get_cap_by_id(int md_id)
{
	struct ccci_per_md *per_md_data = ccci_get_per_md_data(md_id);

	if (!per_md_data)
		return -CCCI_ERR_MD_INDEX_NOT_FOUND;
	return per_md_data->md_capability;
}

int ccci_md_start(unsigned char md_id);
void ccci_md_dump_info(unsigned char md_id,
		       enum modem_dump_flag flag, void *buff, int length);
void ccci_md_exception_handshake(unsigned char md_id, int timeout);

#endif
