/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright (C) 2013 - 2018 Intel Corporation */

#ifndef IPU_PLATFORM_H
#define IPU_PLATFORM_H

#define IPU_NAME			"intel-ipu6"

#if defined(CONFIG_VIDEO_INTEL_IPU6SE)
#define IPU_CPD_FIRMWARE_NAME		"ipu6se_fw.bin"
#else
#define IPU_CPD_FIRMWARE_NAME		"ipu6_fw.bin"
#endif

/*
 * The following definitions are encoded to the media_device's model field so
 * that the software components which uses IPU driver can get the hw stepping
 * information.
 */
#define IPU_MEDIA_DEV_MODEL_NAME		"ipu6"

#if defined(CONFIG_VIDEO_INTEL_IPU6SE)
#define IPU_ISYS_NUM_STREAMS            8       /* Max 8 */
#else
#define IPU_ISYS_NUM_STREAMS            16      /* Max 16 */
#endif

/* declearations, definitions in ipu6.c */
extern const struct ipu_isys_internal_pdata isys_ipdata;
extern const struct ipu_psys_internal_pdata psys_ipdata;
extern const struct ipu_buttress_ctrl isys_buttress_ctrl;
extern const struct ipu_buttress_ctrl psys_buttress_ctrl;

/* definitions in ipu6-isys.c */
extern struct ipu_trace_block isys_trace_blocks[];
/* definitions in ipu6-psys.c */
extern struct ipu_trace_block psys_trace_blocks[];

#endif
