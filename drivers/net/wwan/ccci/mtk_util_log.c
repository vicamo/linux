// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#include <linux/kernel.h>
#include "mtk_util_log.h"

/* default log level */
unsigned int mtk_log_level = MTK_LOG_INFO;

void init_log_level(void)
{
	if (dynamic_log_level > 7) {
		MTK_ERR_LOG("logging",
			    "log level %d not expected(should from 0 to 7), keep default log level 6\n",
			    dynamic_log_level);
		dynamic_log_level = MTK_LOG_INFO;
	}

	mtk_log_level = dynamic_log_level;
}
