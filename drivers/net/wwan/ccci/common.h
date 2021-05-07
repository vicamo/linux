/* SPDX-License-Identifier: GPL-2.0
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef ___COMMON_H__
#define ___COMMON_H__

#include <linux/io.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Register Manipulations */
#define READ_REGISTER_UINT32(reg) \
	(*(volatile u32 * const)(reg))

#define WRITE_REGISTER_UINT32(reg, val) \
	((*(volatile u32 * const)(reg)) = (val))

#define INREG32(x)          READ_REGISTER_UINT32((u32 *)(x))

/* Register Field Access */
#define REG_FLD(width, shift) \
	((u32)((((width) & 0xFF) << 16) | ((shift) & 0xFF)))

#define REG_FLD_WIDTH(field) \
	((u32)(((field) >> 16) & 0xFF))

#define REG_FLD_SHIFT(field) \
	((u32)((field) & 0xFF))

#define REG_FLD_MSK(field) \
	(((u32)((u64)1 << REG_FLD_WIDTH(field)) - 1) \
	<< REG_FLD_SHIFT(field))

#define REG_FLD_GET(field, reg32) \
	(((reg32) & REG_FLD_MSK(field)) >> REG_FLD_SHIFT(field))

#define REG_FLD_VAL(field, val) \
	(((val) << REG_FLD_SHIFT(field)) & REG_FLD_MSK(field))

#define REG_FLD_SET(field, reg32, val) \
	((reg32) = (((reg32) & ~REG_FLD_MSK(field)) | REG_FLD_VAL((field), (val))))

#define REG_SET(reg32, val) ((reg32) = (val))

#define REG_IO_READ32(reg)    readl((volatile void *)(reg))
#define REG_IO_WRITE32(reg, val)   writel((val), (volatile void *)(reg))

#ifdef __cplusplus
}
#endif

#endif // ___COMMON_H__
