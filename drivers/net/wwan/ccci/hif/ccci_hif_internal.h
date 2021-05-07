/* SPDX-License-Identifier: GPL-2.0
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __CCCI_HIF_INTERNAL_H__
#define __CCCI_HIF_INTERNAL_H__

#include "ccci_core.h"
#include "ccci_hif.h"
#include "ccci_modem.h"

#define MAX_TXQ_NUM (16)
#define MAX_RXQ_NUM (16)
#define PACKET_HISTORY_DEPTH 16	/* must be power of 2 */

struct ccci_log {
	struct ccci_header msg;
	u64 tv;
	int dropped;
};

struct ccci_hif_traffic {
#if PACKET_HISTORY_DEPTH
	struct ccci_log tx_history[MAX_TXQ_NUM][PACKET_HISTORY_DEPTH];
	struct ccci_log rx_history[MAX_RXQ_NUM][PACKET_HISTORY_DEPTH];
	int tx_history_ptr[MAX_TXQ_NUM];
	int rx_history_ptr[MAX_RXQ_NUM];
#endif
	unsigned long logic_ch_pkt_cnt[CCCI_MAX_CH_NUM];
	unsigned long logic_ch_pkt_pre_cnt[CCCI_MAX_CH_NUM];
	short seq_nums[2][CCCI_MAX_CH_NUM];

	unsigned long long latest_isr_time;
	unsigned long long latest_q_rx_isr_time[MAX_RXQ_NUM];
	unsigned long long latest_q_rx_time[MAX_RXQ_NUM];

	/* interrupt statistics */
	unsigned long long isr_cnt;
	unsigned long long rx_done_isr_cnt[MAX_RXQ_NUM];
	unsigned long long tx_done_isr_cnt[MAX_TXQ_NUM];
	unsigned long long rx_isr_bat_len_err_cnt[MAX_RXQ_NUM];
	unsigned long long rx_isr_pit_len_err_cnt[MAX_RXQ_NUM];

	/* others */
	unsigned long long poll_pit_empty[MAX_RXQ_NUM];
	unsigned long long rx_tasket_cnt;
	unsigned long long isr_time_bak;
	unsigned long long rx_full_cnt;
	unsigned long long rx_other_isr_cnt[MAX_RXQ_NUM];
	unsigned long long tx_other_isr_cnt[MAX_RXQ_NUM];
};

struct ccci_hif_ops {
	/* must-have */
	int (*send_skb)(unsigned char md_id, unsigned char hif_id,
			int qno, struct sk_buff *skb, int skb_from_pool, int blocking);
	int (*give_more)(unsigned char md_id,
			 unsigned char hif_id, unsigned char qno);
	int (*write_room)(unsigned char md_id,
			  unsigned char hif_id, unsigned char qno);
	int (*start_queue)(unsigned char md_id,
			   unsigned char hif_id, unsigned char qno, enum direction dir);
	int (*stop_queue)(unsigned char md_id,
			  unsigned char hif_id, unsigned char qno, enum direction dir);
	int (*dump_status)(unsigned char md_id, unsigned char hif_id,
			   enum modem_dump_flag dump_flag, void *data, int length);
	int (*set_wakeup_src)(unsigned char md_id,
			      unsigned char hif_id, int value);
	int (*hif_start)(unsigned char md_id, unsigned char hif_id);
	int (*hif_stop)(unsigned char md_id, unsigned char hif_id);
	int (*hif_stop_for_ee)(unsigned char md_id, unsigned char hif_id);
	int (*hif_clear)(unsigned char md_id, unsigned char hif_id);
	int (*hif_reset)(unsigned char md_id,
			 unsigned char hif_id, unsigned char is_hw);
	int (*hif_clear_all_queue)(unsigned char md_id,
				   unsigned char hif_id, enum direction dir);
	int (*hif_allqreset_work)(unsigned char md_id, unsigned char hif_id);
};

enum RX_COLLECT_RESULT {
	ONCE_MORE,
	ALL_CLEAR,
	LOW_MEMORY,
	ERROR_STOP,
};

static void ccci_md_dump_log_rec(unsigned char md_id, struct ccci_log *log)
{
	u64 ts_nsec = log->tv;
	unsigned long rem_nsec;

	if (ts_nsec == 0)
		return;
	rem_nsec = do_div(ts_nsec, 1000000000);
	if (!log->dropped)
		MTK_DEBUG_LOG(CORE,
			      "%08X %08X %08X %08X  %5lu.%06lu\n",
			      log->msg.data[0], log->msg.data[1],
			      *(((u32 *)&log->msg) + 2), log->msg.reserved,
			      (unsigned long)ts_nsec, rem_nsec / 1000);
	else
		MTK_DEBUG_LOG(CORE,
			      "%08X %08X %08X %08X  %5lu.%06lu -\n",
			      log->msg.data[0], log->msg.data[1],
			      *(((u32 *)&log->msg) + 2), log->msg.reserved,
			      (unsigned long)ts_nsec, rem_nsec / 1000);
}

static inline void ccci_md_dump_log_history(unsigned char md_id,
					    struct ccci_hif_traffic *tinfo,
					    int dump_multi_rec,
					    int tx_queue_num, int rx_queue_num)
{
#ifdef PACKET_HISTORY_DEPTH
	int i, j, tx_num, rx_num;

	tx_num = (tx_queue_num < MAX_TXQ_NUM) ? tx_queue_num : MAX_TXQ_NUM - 1;
	rx_num = (rx_queue_num < MAX_RXQ_NUM) ? rx_queue_num : MAX_RXQ_NUM - 1;

	if (dump_multi_rec) {
		for (i = 0; i <= tx_num; i++) {
			MTK_DEBUG_LOG(CORE,
				      "dump txq%d packet history, ptr=%d\n",
				      i, tinfo->tx_history_ptr[i]);
			for (j = 0; j < PACKET_HISTORY_DEPTH; j++)
				ccci_md_dump_log_rec(md_id,
						     &tinfo->tx_history[i][j]);
		}
		for (i = 0; i <= rx_num; i++) {
			MTK_DEBUG_LOG(CORE,
				      "dump rxq%d packet history, ptr=%d\n",
				      i, tinfo->rx_history_ptr[i]);
			for (j = 0; j < PACKET_HISTORY_DEPTH; j++)
				ccci_md_dump_log_rec(md_id,
						     &tinfo->rx_history[i][j]);
		}
	} else {
		if (tx_num >= 0) {
			MTK_DEBUG_LOG(CORE,
				      "dump txq%d packet history, ptr=%d\n",
				      tx_num, tinfo->tx_history_ptr[tx_num]);
			for (j = 0; j < PACKET_HISTORY_DEPTH; j++)
				ccci_md_dump_log_rec(md_id,
						     &tinfo->tx_history[tx_num][j]);
		}

		if (rx_num >= 0) {
			MTK_DEBUG_LOG(CORE,
				      "dump rxq%d packet history, ptr=%d\n",
				      rx_num, tinfo->rx_history_ptr[rx_num]);
			for (j = 0; j < PACKET_HISTORY_DEPTH; j++)
				ccci_md_dump_log_rec(md_id,
						     &tinfo->rx_history[rx_num][j]);
		}
	}
#endif
}

static inline void *ccci_hif_get_by_id(unsigned char md_id,
				       unsigned char hif_id)
{
	if (md_id >= MAX_MD_NUM || hif_id >= HIF_ID_MAX) {
		MTK_ERR_LOG(CORE,
			    "ccci_hif_get_by_id md_id = %u, hif_id = %u\n",
			    md_id, hif_id);
		return NULL;
	} else {
		return ccci_hif[md_id][hif_id];
	}
}

#endif
