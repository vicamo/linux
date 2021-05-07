/* SPDX-License-Identifier: GPL-2.0
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __MT_CCCI_COMMON_H__
#define __MT_CCCI_COMMON_H__
#include <asm/setup.h>
#include <linux/skbuff.h>

extern unsigned short brom_dl_flag;

/* All code owned by CCCI should use modem index starting from ZERO
 */
enum MD_SYS {
	/* MD SYS name starts at "1", but internal index starts from 0 */
	MD_SYS1 = 0,
	MAX_MD_NUM
};

struct ccci_header {
	/* do NOT assume data[1] is data length in rx */
	u32 data[2];
	u16 channel:16;
	u16 seq_num:15;
	u16 assert_bit:1;
	u32 reserved;
} __packed;
#define CCCI_H_LEN sizeof(struct ccci_header)
/* CCCI_H_LEN + reserved space that is used in exception flow */
#define CCCI_H_ELEN 128

struct lhif_header {
	u16 pdcp_count;
	u8 flow:4;
	u8 f:3;
	u8 reserved:1;
	u8 netif:5;
	u8 nw_type:3;
} __packed;

/* ====================== */
/* domain info			  */
/* ---------------------- */
enum{
	MPU_DOMAIN_ID_AP = 0,
	MPU_DOMAIN_ID_MD = 1,
	MPU_DOMAIN_ID_MD3 = 5,
	MPU_DOMAIN_ID_MDHW = 7,
	MPU_DOMAIN_ID_TOTAL_NUM,
};

/* ==================================================================== */
/* CCCI error number definition */
/* ==================================================================== */
/* CCCI error number region */
#define CCCI_ERR_MODULE_INIT_START_ID		(0)
#define CCCI_ERR_COMMON_REGION_START_ID		(100)
#define CCCI_ERR_CCIF_REGION_START_ID		(200)
#define CCCI_ERR_CCCI_REGION_START_ID		(300)
#define CCCI_ERR_LOAD_IMG_START_ID		(400)

/* CCCI error number */
#define CCCI_ERR_MODULE_INIT_O			(CCCI_ERR_MODULE_INIT_START_ID + 0)
#define CCCI_ERR_INIT_DEV_NODE_FAIL		(CCCI_ERR_MODULE_INIT_START_ID + 1)
#define CCCI_ERR_INIT_PLATFORM_FAIL		(CCCI_ERR_MODULE_INIT_START_ID + 2)
#define CCCI_ERR_MK_DEV_NODE_FAIL		(CCCI_ERR_MODULE_INIT_START_ID + 3)
#define CCCI_ERR_INIT_LOGIC_LAYER_FAIL		(CCCI_ERR_MODULE_INIT_START_ID + 4)
#define CCCI_ERR_INIT_MD_CTRL_FAIL		(CCCI_ERR_MODULE_INIT_START_ID + 5)
#define CCCI_ERR_INIT_CHAR_DEV_FAIL		(CCCI_ERR_MODULE_INIT_START_ID + 6)
#define CCCI_ERR_INIT_TTY_FAIL			(CCCI_ERR_MODULE_INIT_START_ID + 7)
#define CCCI_ERR_INIT_IPC_FAIL			(CCCI_ERR_MODULE_INIT_START_ID + 8)
#define CCCI_ERR_INIT_RPC_FAIL			(CCCI_ERR_MODULE_INIT_START_ID + 9)
#define CCCI_ERR_INIT_FS_FAIL			(CCCI_ERR_MODULE_INIT_START_ID + 10)
#define CCCI_ERR_INIT_CCMNI_FAIL		(CCCI_ERR_MODULE_INIT_START_ID + 11)
#define CCCI_ERR_INIT_VIR_CHAR_FAIL		(CCCI_ERR_MODULE_INIT_START_ID + 12)

/* ---- Common */
#define CCCI_ERR_FATAL_ERR			(CCCI_ERR_COMMON_REGION_START_ID + 0)
#define CCCI_ERR_ASSERT_ERR			(CCCI_ERR_COMMON_REGION_START_ID + 1)
#define CCCI_ERR_MD_IN_RESET			(CCCI_ERR_COMMON_REGION_START_ID + 2)
#define CCCI_ERR_RESET_NOT_READY		(CCCI_ERR_COMMON_REGION_START_ID + 3)
#define CCCI_ERR_GET_MEM_FAIL			(CCCI_ERR_COMMON_REGION_START_ID + 4)
#define CCCI_ERR_GET_SMEM_SETTING_FAIL		(CCCI_ERR_COMMON_REGION_START_ID + 5)
#define CCCI_ERR_INVALID_PARAM			(CCCI_ERR_COMMON_REGION_START_ID + 6)
#define CCCI_ERR_LARGE_THAN_BUF_SIZE		(CCCI_ERR_COMMON_REGION_START_ID + 7)
#define CCCI_ERR_GET_MEM_LAYOUT_FAIL		(CCCI_ERR_COMMON_REGION_START_ID + 8)
#define CCCI_ERR_MEM_CHECK_FAIL			(CCCI_ERR_COMMON_REGION_START_ID + 9)
#define CCCI_IPO_H_RESTORE_FAIL			(CCCI_ERR_COMMON_REGION_START_ID + 10)

/* ---- CCIF */
#define CCCI_ERR_CCIF_NOT_READY			(CCCI_ERR_CCIF_REGION_START_ID + 0)
#define CCCI_ERR_CCIF_CALL_BACK_HAS_REGISTERED	(CCCI_ERR_CCIF_REGION_START_ID + 1)
#define CCCI_ERR_CCIF_GET_NULL_POINTER		(CCCI_ERR_CCIF_REGION_START_ID + 2)
#define CCCI_ERR_CCIF_UN_SUPPORT		(CCCI_ERR_CCIF_REGION_START_ID + 3)
#define CCCI_ERR_CCIF_NO_PHYSICAL_CHANNEL	(CCCI_ERR_CCIF_REGION_START_ID + 4)
#define CCCI_ERR_CCIF_INVALID_RUNTIME_LEN	(CCCI_ERR_CCIF_REGION_START_ID + 5)
#define CCCI_ERR_CCIF_INVALID_MD_SYS_ID		(CCCI_ERR_CCIF_REGION_START_ID + 6)
#define CCCI_ERR_CCIF_GET_HW_INFO_FAIL		(CCCI_ERR_CCIF_REGION_START_ID + 9)

/* ---- CCCI */
#define CCCI_ERR_INVALID_LOGIC_CHANNEL_ID	(CCCI_ERR_CCCI_REGION_START_ID + 0)
#define CCCI_ERR_PUSH_RX_DATA_TO_TX_CHANNEL	(CCCI_ERR_CCCI_REGION_START_ID + 1)
#define CCCI_ERR_REG_CALL_BACK_FOR_TX_CHANNEL	(CCCI_ERR_CCCI_REGION_START_ID + 2)
#define CCCI_ERR_LOGIC_CH_HAS_REGISTERED	(CCCI_ERR_CCCI_REGION_START_ID + 3)
#define CCCI_ERR_MD_NOT_READY			(CCCI_ERR_CCCI_REGION_START_ID + 4)
#define CCCI_ERR_ALLOCATE_MEMORY_FAIL		(CCCI_ERR_CCCI_REGION_START_ID + 5)
#define CCCI_ERR_CREATE_CCIF_INSTANCE_FAIL	(CCCI_ERR_CCCI_REGION_START_ID + 6)
#define CCCI_ERR_REPEAT_CHANNEL_ID		(CCCI_ERR_CCCI_REGION_START_ID + 7)
#define CCCI_ERR_KFIFO_IS_NOT_READY		(CCCI_ERR_CCCI_REGION_START_ID + 8)
#define CCCI_ERR_GET_NULL_POINTER		(CCCI_ERR_CCCI_REGION_START_ID + 9)
#define CCCI_ERR_GET_RX_DATA_FROM_TX_CHANNEL	(CCCI_ERR_CCCI_REGION_START_ID + 10)
#define CCCI_ERR_CHANNEL_NUM_MIS_MATCH		(CCCI_ERR_CCCI_REGION_START_ID + 11)
#define CCCI_ERR_START_ADDR_NOT_4BYTES_ALIGN	(CCCI_ERR_CCCI_REGION_START_ID + 12)
#define CCCI_ERR_NOT_DIVISIBLE_BY_4		(CCCI_ERR_CCCI_REGION_START_ID + 13)
#define CCCI_ERR_MD_AT_EXCEPTION		(CCCI_ERR_CCCI_REGION_START_ID + 14)
#define CCCI_ERR_MD_CB_HAS_REGISTER		(CCCI_ERR_CCCI_REGION_START_ID + 15)
#define CCCI_ERR_MD_INDEX_NOT_FOUND		(CCCI_ERR_CCCI_REGION_START_ID + 16)
#define CCCI_ERR_DROP_PACKET			(CCCI_ERR_CCCI_REGION_START_ID + 17)
#define CCCI_ERR_PORT_RX_FULL			(CCCI_ERR_CCCI_REGION_START_ID + 18)
#define CCCI_ERR_SYSFS_NOT_READY		(CCCI_ERR_CCCI_REGION_START_ID + 19)
#define CCCI_ERR_IPC_ID_ERROR			(CCCI_ERR_CCCI_REGION_START_ID + 20)
#define CCCI_ERR_FUNC_ID_ERROR			(CCCI_ERR_CCCI_REGION_START_ID + 21)
#define CCCI_ERR_INVALID_QUEUE_INDEX		(CCCI_ERR_CCCI_REGION_START_ID + 21)
#define CCCI_ERR_HIF_NOT_POWER_ON		(CCCI_ERR_CCCI_REGION_START_ID + 22)

/* ---- Load image error */
#define CCCI_ERR_LOAD_IMG_NOMEM			(CCCI_ERR_LOAD_IMG_START_ID + 0)
#define CCCI_ERR_LOAD_IMG_FILE_OPEN		(CCCI_ERR_LOAD_IMG_START_ID + 1)
#define CCCI_ERR_LOAD_IMG_FILE_READ		(CCCI_ERR_LOAD_IMG_START_ID + 2)
#define CCCI_ERR_LOAD_IMG_KERN_READ		(CCCI_ERR_LOAD_IMG_START_ID + 3)
#define CCCI_ERR_LOAD_IMG_NO_ADDR		(CCCI_ERR_LOAD_IMG_START_ID + 4)
#define CCCI_ERR_LOAD_IMG_NO_FIRST_BOOT		(CCCI_ERR_LOAD_IMG_START_ID + 5)
#define CCCI_ERR_LOAD_IMG_LOAD_FIRM		(CCCI_ERR_LOAD_IMG_START_ID + 6)
#define CCCI_ERR_LOAD_IMG_FIRM_NULL		(CCCI_ERR_LOAD_IMG_START_ID + 7)
#define CCCI_ERR_LOAD_IMG_CHECK_HEAD		(CCCI_ERR_LOAD_IMG_START_ID + 8)
#define CCCI_ERR_LOAD_IMG_SIGN_FAIL		(CCCI_ERR_LOAD_IMG_START_ID + 9)
#define CCCI_ERR_LOAD_IMG_CIPHER_FAIL		(CCCI_ERR_LOAD_IMG_START_ID + 10)
#define CCCI_ERR_LOAD_IMG_MD_CHECK		(CCCI_ERR_LOAD_IMG_START_ID + 11)
#define CCCI_ERR_LOAD_IMG_DSP_CHECK		(CCCI_ERR_LOAD_IMG_START_ID + 12)
#define CCCI_ERR_LOAD_IMG_ABNORAL_SIZE		(CCCI_ERR_LOAD_IMG_START_ID + 13)
#define CCCI_ERR_LOAD_IMG_NOT_FOUND		(CCCI_ERR_LOAD_IMG_START_ID + 13)

/* AP<->MD messages on control or system channel */
enum {
	/* Control channel, MD->AP */
	CTL_ID_HS1_MSG = 0x0,
	CTL_ID_HS2_MSG = 0x1,
	CTL_ID_HS3_MSG = 0x2,
	CTL_ID_MD_RESET = 0x3, /* deprecated */
	CTL_ID_MD_EX = 0x4,
	CCCI_DRV_VER_ERROR = 0x5,
	CTL_ID_MD_EX_REC_OK = 0x6,
	MD_EX_RESUME = 0x7, /* deprecated */
	CTL_ID_MD_EX_PASS = 0x8,
	CTL_ID_PORT_ENUM = 0x9,
	MD_INIT_CHK_ID = 0x5555FFFF,
	MD_EX_CHK_ID = 0x45584350,
	MD_EX_REC_OK_CHK_ID = 0x45524543,
};

enum {
	/* bit0-bit15: modem capabilities related with ccci, ccci+ccmni drivers */
	MODEM_CAP_NAPI = (1 << 0),
	MODEM_CAP_TXBUSY_STOP = (1 << 1),
	MODEM_CAP_SGIO = (1 << 2),
	/* bit16-bit31: for modem capability only related with ccmni driver */
	MODEM_CAP_CCMNI_DISABLE = (1 << 16),
	MODEM_CAP_DATA_ACK_DVD = (1 << 17),
	MODEM_CAP_CCMNI_SEQNO = (1 << 18),
	MODEM_CAP_CCMNI_IRAT = (1 << 19),
	MODEM_CAP_WORLD_PHONE = (1 << 20),
	/* Dependent on DATA ACK DEVICE feature */
	MODEM_CAP_CCMNI_MQ = (1 << 21),
	MODEM_CAP_DIRECT_TETHERING = (1 << 22),
};

enum MD_STATE {
	INVALID = 0, /* no traffic */
	GATED, /* no traffic */
	BOOT_WAITING_FOR_HS1,
	BOOT_WAITING_FOR_HS2,
	READY,
	EXCEPTION,
	RESET, /* no traffic */
	WAITING_TO_STOP,
	STOPPED,
	MD_STATE_MAX,
}; /* for CCCI and CCMNI, broadcast by FSM */

enum HIF_STATE {
	RX_IRQ, /* broadcast by HIF, only for NAPI! */
	RX_FLUSH, /* broadcast by HIF only for GRO! */
	TX_IRQ, /* broadcast by HIF, only for network! */
	TX_FULL, /* broadcast by HIF, only for network! */
};

/***********CCCI exception API********************/
#define RESTART_THIN_MD_PATTER		(0xBAEBAE10)

/* CCCI exception step */
#define AP_CCCI_CORE_INIT_READY		BIT(1)
#define AP_CCCI_INIT_MD_READY		BIT(2)
#define AP_CCCI_HS1_DONE		BIT(3)
#define	AP_CCCI_HS2_DONE		BIT(4)
#define AP_CCCI_EX_ISR_ENTER		BIT(5)
#define AP_HIF_EX_HS1			BIT(6)
#define AP_HIF_EX_HS2			BIT(7)
#define AP_HIF_EX_HS3			BIT(8)
#define AP_CCCI_EX_HS1_DONE		BIT(9)
#define AP_CCCI_EX_HS2_DONE		BIT(10)
#define WDT_ISR_TOP_PART_ENTRY		BIT(11)
#define WDT_ISR_BOTTOM_PART_ENTRY	BIT(12)
#define DUMP_MD_REGS_BEFORE		BIT(13)
#define DUMP_MD_REGS_AFTER		BIT(14)
#define ALLOC_MD_DATA_MEM_FAILED	BIT(15)

/* md exception type */
#define MDEE				BIT(1)
#define MDTO				BIT(2)
#define MDWDT				BIT(3)
#define FORCED				BIT(4)
#define HANG_1				BIT(5)
#define HANG_2				BIT(6)
#define HANG_3				BIT(7)
#define MD_SYNC_TO			BIT(8)
#define MD_DAPC_VIOLATION		BIT(9)
#define MD_MPU_VIOLATION		BIT(10)

#define CCCI_DUMP_ATTR_RING		BIT(1)

struct ccci_dump_buffer {
	void *buffer;
	unsigned int buf_size;
	unsigned int data_size;
	unsigned int write_pos;
	unsigned int max_num;
	unsigned int attr;
	spinlock_t lock; /* protects access to dump buffer */
};

/* CCCI dump */
#define CCCI_DUMP_TIME_FLAG		BIT(0)
#define CCCI_DUMP_CLR_BUF_FLAG		BIT(1)
#define CCCI_DUMP_CURR_FLAG		BIT(2)
enum {
	CCCI_DUMP_INIT = 0,
	CCCI_DUMP_BOOTUP,
	CCCI_DUMP_NORMAL,
	CCCI_DUMP_REPEAT,
	CCCI_DUMP_MEM_DUMP,
	CCCI_DUMP_HISTORY,
	CCCI_DUMP_MAX,
};

void ccci_util_mem_dump(int md_id, int buf_type, void *start_addr, int len);
int ccci_dump_write(int md_id, int buf_type, unsigned int flag,
		    const char *fmt, ...);

#endif
