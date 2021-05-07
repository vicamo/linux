/* SPDX-License-Identifier: GPL-2.0
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __MTK_UTIL_LOG_H__
#define __MTK_UTIL_LOG_H__

#define CCCI_TAG		"ccci"

#define MTK_CRIT(pdev, tag, fmt, args...)  pci_crit(pdev, "%s:%s: " fmt, tag, __func__, ##args)
#define MTK_ERR(pdev, tag, fmt, args...)   pci_err(pdev, "%s:%s: " fmt, tag, __func__, ##args)
#define MTK_NOTICE(pdev, tag, fmt, args...) \
	pci_notice(pdev, "%s:%s: " fmt, tag, __func__, ##args)
#define MTK_INFO(pdev, tag, fmt, args...)  pci_info(pdev, "%s:%s: " fmt, tag, __func__, ##args)
#define MTK_DBG(pdev, tag, fmt, args...)   pci_dbg(pdev, "%s: " fmt, tag, ##args)

#define MTK_DINFO(dev, tag, fmt, args...)  dev_info(dev, "%s:%s: " fmt, tag, __func__, ##args)

#define MTK_PR_CRIT(tag, fmt, args...)   pr_crit(CCCI_TAG ":%s:%s: " fmt, tag, __func__, ##args)
#define MTK_PR_ERR(tag, fmt, args...)    pr_err(CCCI_TAG ":%s:%s: " fmt, tag, __func__, ##args)
#define MTK_PR_WARN(tag, fmt, args...)   pr_warn(CCCI_TAG ":%s:%s: " fmt, tag, __func__, ##args)
#define MTK_PR_NOTICE(tag, fmt, args...) \
	pr_notice(CCCI_TAG ":%s:%s: " fmt, tag, __func__, ##args)
#define MTK_PR_INFO(tag, fmt, args...)   pr_info(CCCI_TAG ":%s:%s: " fmt, tag, __func__, ##args)
#define MTK_PR_INFO_RL(tag, fmt, args...) \
	pr_info_ratelimited(CCCI_TAG ":%s:%s: " fmt, tag, __func__, ##args)
#define MTK_PR_DBG(tag, fmt, args...)    pr_debug("%s: " fmt, tag, ##args)
#define MTK_PR_DBG_RL(tag, fmt, args...)    pr_debug_ratelimited("%s: " fmt, tag, ##args)

#endif /*__MTK_UTIL_LOG_H__ */
