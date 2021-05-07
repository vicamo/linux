/* SPDX-License-Identifier: GPL-2.0
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __MODEM_CD_H__
#define __MODEM_CD_H__

#include "../ccci_core/ccci_config.h"
#include "../ccci_core/ccci_bm.h"
#include "ccci_hif_internal.h"
#include "ccci_hw_driver/ccci_driver_cldma.h"
#include "../mtk_pci.h"

#define CLDMA_TXQ_NUM CLDMA_TQ_NUM
#define CLDMA_RXQ_NUM CLDMA_RQ_NUM
#define NORMAL_TXQ_NUM CLDMA_TQ_NUM
#define NORMAL_RXQ_NUM CLDMA_TQ_NUM

#define MAX_BD_NUM (MAX_SKB_FRAGS + 1)

/* CPU information */
#define CTRL_GET_CUR_CPU(cpu) {\
	*(cpu) = get_cpu(); \
	put_cpu(); \
}

extern int normal_tx_queue_buffer_size[CLDMA_TXQ_NUM];
extern struct mutex ctl_cfg_mutex;
extern bool da_down_stage_flag;

enum queue_type {
	SHARED_Q = 0,
	DEDICATED_Q,
};

struct cldma_request {
	void *gpd;		/* virtual address for CPU */
	dma_addr_t gpd_addr;	/* physical address for DMA */
	struct sk_buff *skb;
	dma_addr_t data_buffer_ptr_saved;
	struct list_head entry;
	struct list_head bd;
	/* inherit from skb */
	/* bit7: override or not; bit0: IOC setting */
	unsigned char ioc_override;
} __packed;

enum cldma_ring_type {
	RING_GPD = 0,
	RING_GPD_BD = 1,
	RING_SPD = 2,
};

struct md_cd_queue;

/* cldma_ring is quite light, most of ring buffer opertions require queue struct. */
struct cldma_ring {
	struct list_head gpd_ring;	/* ring of struct cldma_request */
	int length;		/* number of struct cldma_request */
	int pkt_size;		/* size of each packet in ring */
	enum cldma_ring_type type;

	int (*handle_tx_request)(struct md_cd_queue *queue,
				 struct cldma_request *req, struct sk_buff *skb,
		unsigned int ioc_override);
	int (*handle_rx_done)(struct md_cd_queue *queue,
			      int budget, int blocking);
	int (*handle_tx_done)(struct md_cd_queue *queue,
			      int budget, int blocking);
};

#define QUEUE_LEN(a) (sizeof(a) / sizeof(struct md_cd_queue))

struct md_cd_queue {
	unsigned char index;
	struct ccci_modem *modem;
	struct cldma_ring *tr_ring;
	struct cldma_request *tr_done;
	int budget;		/* same as ring buffer size by default */
	struct cldma_request *rx_refill;	/* only for Rx */
	struct cldma_request *tx_xmit;	/* only for Tx */
	enum queue_type q_type;
	wait_queue_head_t req_wq;	/* only for Tx */
	spinlock_t ring_lock;

	struct workqueue_struct *worker;
	struct work_struct cldma_rx_work;
	struct delayed_work cldma_tx_work;

	wait_queue_head_t rx_wq;
	struct task_struct *rx_thread;

	unsigned char hif_id;
	enum direction dir;
	unsigned int busy_count;
};

struct md_cd_ctrl {
	struct md_cd_queue txq[CLDMA_TXQ_NUM];
	struct md_cd_queue rxq[CLDMA_RXQ_NUM];
	unsigned short txq_active;
	unsigned short rxq_active;
	unsigned short txq_started;
	atomic_t cldma_irq_enabled;

	spinlock_t cldma_timeout_lock; /* protects CLDMA, not only for timeout checking */
	unsigned char md_id;
	unsigned char hif_id;
	unsigned char cfg_id;
	struct ccci_hif_traffic traffic_info;
	atomic_t wakeup_src;
	unsigned int tx_busy_warn_cnt;
	/* assuming T/R GPD/BD/SPD have the same size	 */
	struct dma_pool *gpd_dmapool;
	struct cldma_ring normal_tx_ring[NORMAL_TXQ_NUM];
	struct cldma_ring normal_rx_ring[NORMAL_RXQ_NUM];
#ifdef CONFIG_PM
	struct md_pm_entity *pm_entity;
#endif
	struct ccci_hif_ops *ops;
	void *hif_hw_info;
	unsigned char is_late_init;
};

struct cldma_tgpd {
	u8 gpd_flags;
	/* original checksum bits, used for debug. 1: Tx in, 2: Tx done */
	u16 debug_tx;
	u8 debug_id;
	u32 next_gpd_ptr_h;
	u32 next_gpd_ptr_l;
	u32 data_buff_bd_ptr_h;
	u32 data_buff_bd_ptr_l;
	u16 data_buff_len;
	u16 non_used1;
} __packed;

struct cldma_rgpd {
	u8 gpd_flags;
	u8 non_used; /* original checksum bits */
	u16 data_allow_len;
	u32 next_gpd_ptr_h;
	u32 next_gpd_ptr_l;
	u32 data_buff_bd_ptr_h;
	u32 data_buff_bd_ptr_l;
	u16 data_buff_len;
	u8 non_used1;
	u8 debug_id;
} __packed;

struct cldma_tbd {
	u8 bd_flags;
	u8 non_used; /* original checksum bits */
	u16 non_used2;
	u32 next_bd_ptr_h;
	u32 next_bd_ptr_l;
	u32 data_buff_ptr_h;
	u32 data_buff_ptr_l;
	u16 data_buff_len;
	u16 non_used1;
} __packed;

int ccci_cldma_hif_hw_init(unsigned char hif_id, unsigned char md_id);
int ccci_cldma_hif_init(unsigned char hif_id, unsigned char md_id);
int ccci_cldma_exception(unsigned char md_id,
			 unsigned char hif_id, enum hif_ex_stage stage);

static inline int ccci_cldma_hif_send_skb(unsigned char md_id,
					  unsigned char hif_id, int tx_qno, struct sk_buff *skb,
					  int from_pool, int blocking)
{
	struct md_cd_ctrl *md_ctrl =
		(struct md_cd_ctrl *)ccci_hif_get_by_id(md_id, hif_id);
	if (md_ctrl)
		return md_ctrl->ops->send_skb(md_id,
			hif_id, tx_qno, skb, from_pool, blocking);
	else
		return -1;
}

static inline int ccci_cldma_hif_dump_status(unsigned int md_id,
					     unsigned int hif_id,
					     enum modem_dump_flag dump_flag,
					     void *data, int length)
{
	struct md_cd_ctrl *md_ctrl =
		(struct md_cd_ctrl *)ccci_hif_get_by_id(md_id, hif_id);

	if (md_ctrl)
		return md_ctrl->ops->dump_status(md_id,
			hif_id, dump_flag, data, length);
	else
		return -1;
}

static inline int ccci_cldma_hif_start(unsigned char md_id,
				       unsigned char hif_id)
{
	struct md_cd_ctrl *md_ctrl =
		(struct md_cd_ctrl *)ccci_hif_get_by_id(md_id, hif_id);
	if (md_ctrl)
		return md_ctrl->ops->hif_start(md_id, hif_id);
	else
		return -1;
}

static inline void ccci_cldma_hif_stop(unsigned char md_id,
				       unsigned char hif_id)
{
	struct md_cd_ctrl *md_ctrl =
		(struct md_cd_ctrl *)ccci_hif_get_by_id(md_id, hif_id);

	if (md_ctrl)
		md_ctrl->ops->hif_stop(md_id, hif_id);
}

static inline void ccci_cldma_hif_reset(unsigned char md_id,
					unsigned char hif_id, unsigned char is_hw)
{
	struct md_cd_ctrl *md_ctrl =
		(struct md_cd_ctrl *)ccci_hif_get_by_id(md_id, hif_id);

	if (md_ctrl)
		md_ctrl->ops->hif_reset(md_id, hif_id, is_hw);
}

void *cldma_hif_fill_rt_header(unsigned char md_id,
			       unsigned char hif_id, int packet_size,
			       unsigned int tx_ch, unsigned int txqno);

void *ccci_cldma_get_hw_info(unsigned char md_id,
			     unsigned int hif_id, struct mtk_pci_dev *mtk_dev);

int ccci_cldma_late_init(unsigned char md_id, unsigned char hif_id);

void cldma_hif_exit(unsigned char md_id, unsigned char hif_id);

void switch_cldma_cfg(unsigned char md_id,
		      unsigned char hif_id, unsigned char cfg_id);

int ccci_cldma_write_room(unsigned char md_id,
			  unsigned char hif_id, unsigned char qno);
#endif /* __MODEM_CD_H__ */
