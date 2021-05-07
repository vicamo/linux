/* SPDX-License-Identifier: GPL-2.0
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef _MT_SYNC_WRITE_H
#define _MT_SYNC_WRITE_H

#if defined(__KERNEL__)

#include <asm/cacheflush.h>

#define mt_reg_sync_writel(v, a) \
	do {	\
		__raw_writel((v), (void __force __iomem *)((a)));	\
		/* ordering guarantee */ \
		mb();  \
	} while (0)

#define mt_reg_sync_writew(v, a) \
	do {	\
		__raw_writew((v), (void __force __iomem *)((a)));	\
		/* ordering guarantee */ \
		mb();  \
	} while (0)

#define mt_reg_sync_writeb(v, a) \
	do {	\
		__raw_writeb((v), (void __force __iomem *)((a)));	\
		/* ordering guarantee */ \
		mb();  \
	} while (0)

#else				/* __KERNEL__ */

#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

#define mt_reg_sync_writel(v, a)		reg_sync_writel(v, a)
#define mt_reg_sync_writew(v, a)		reg_sync_writew(v, a)
#define mt_reg_sync_writeb(v, a)		reg_sync_writeb(v, a)

/* memory barrier */
#define mb()   \
	{	 \
		__asm__ __volatile__ ("dsb" : : : "memory"); \
	}

#define reg_sync_writel(v, a) \
	do {	\
		*(volatile unsigned int *)(a) = (v);	\
		/* add memory barrier */ \
		mb(); \
	} while (0)

#define reg_sync_writew(v, a) \
	do {	\
		*(volatile unsigned short *)(a) = (v);	  \
		/* add memory barrier */ \
		mb(); \
	} while (0)

#define reg_sync_writeb(v, a) \
	do {	\
		*(volatile unsigned char *)(a) = (v);	 \
		/* add memory barrier */ \
		mb(); \
	} while (0)

#endif				/* __KERNEL__ */

#endif				/* !_MT_SYNC_WRITE_H */
