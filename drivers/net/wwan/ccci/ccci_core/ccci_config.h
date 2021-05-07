/* SPDX-License-Identifier: GPL-2.0
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __ECCCI_INTERNAL_OPTION__
#define __ECCCI_INTERNAL_OPTION__

#define CCCI_MTU            (3568) /* 3.5kB -16 */
#define CCCI_NET_MTU        (1500)
#define SKB_POOL_SIZE_64K   (50)
#define SKB_POOL_SIZE_4K    (256)
#define SKB_POOL_SIZE_1_5K  (256)
#define SKB_POOL_SIZE_16    (64)
/* reload pool if pool size dropped below 1/RELOAD_TH */
#define RELOAD_TH           (3)

/* EE dump customization */
#define CCCI_SMEM_SIZE_RUNTIME_AP (0x800) /* AP runtime data size */
#define CCCI_SMEM_SIZE_RUNTIME_MD (0x800) /* MD runtime data size */

/* ccci logic channel enable & disable flag */
#define CCCI_CHAN_ENABLE (1)
#define CCCI_CHAN_DISABLE (0)

/* port name */
#define DEVICE_POST_DUMP_PORT_NAME		("ttyDUMP")
#define DEVICE_MINIDUMP_NOTIFY_PORT_NAME	("minidump_notify")

#endif
