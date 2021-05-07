// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#include <linux/types.h>

#include "ccci_debug.h"
#include "ccci_core.h"
#include "ccci_hif_cldma.h"
#include "ccci_hif_mhccif.h"

#define TAG "hif"

enum hif_id_type ccci_hif_path[MAX_MD_NUM][HIF_PATH_MAX];

void *ccci_hif[MAX_MD_NUM][HIF_ID_MAX] = {0};

int ccci_hif_get_queue_mtu(unsigned char md_id,
			   unsigned int path_id, unsigned char qno)
{
	unsigned int mtu = CCCI_MTU;
	unsigned char hif_id = ccci_hif_path[md_id][path_id];

	switch (hif_id) {
	case HIF_ID_CLDMA_PCIE:
	case HIF_ID_CLDMA0_PCIE:
		mtu = normal_tx_queue_buffer_size[qno];
		break;
	}
	return mtu;
}

void ccci_switch_hif_cfg(unsigned char md_id,
			 enum hif_path_type path_id, unsigned int cfg_id)
{
	unsigned char hif_id;

	if (path_id > HIF_PATH_MAX) {
		MTK_ERR_LOG(TAG, "invalid input:path id is error\n");
		return;
	}
	hif_id = ccci_hif_path[md_id][path_id];
	switch (hif_id) {
	case HIF_ID_CLDMA_PCIE:
	case HIF_ID_CLDMA0_PCIE:
		switch_cldma_cfg(md_id, hif_id, cfg_id);
		break;
	default:
		break;
	}
}

int ccci_hif_init(unsigned char md_id, unsigned int path_flag)
{
	unsigned char hif_id = -1;
	int ret = 0;
	enum hif_path_type pflag = HIF_PATH_CTRL;

	while (pflag < HIF_PATH_MAX) {
		if ((1 << pflag) & path_flag)
			hif_id = ccci_hif_path[md_id][pflag];
		else
			hif_id = -1;

		switch (hif_id) {
		case HIF_ID_CLDMA_PCIE:
		case HIF_ID_CLDMA0_PCIE:
			ret = ccci_cldma_hif_init(md_id, hif_id);
			break;
		case HIF_ID_PCIE:
			ret = ccci_mhccif_hif_init(md_id, hif_id);
			break;
		default:
			break;
		}
		if (ret != 0) {
			MTK_ERR_LOG(TAG,
				    "failed to init hif, hif_id = %d\n", hif_id);
			break;
		}

		pflag++;
	}

	return ret;
}

int ccci_hif_hw_init(unsigned char md_id, unsigned int path_flag)
{
	unsigned char hif_id;
	int ret = 0;
	enum hif_path_type pflag = HIF_PATH_CTRL;

	while (pflag < HIF_PATH_MAX) {
		if ((1 << pflag) & path_flag)
			hif_id = ccci_hif_path[md_id][pflag];
		else
			hif_id = -1;

		switch (hif_id) {
		case HIF_ID_CLDMA_PCIE:
		case HIF_ID_CLDMA0_PCIE:
			ret = ccci_cldma_hif_hw_init(md_id, hif_id);
			break;
		default:
			break;
		}
		if (ret != 0) {
			MTK_ERR_LOG(TAG,
				    "failed to init hif, hif_id = %d\n", hif_id);
			break;
		}

		pflag++;
	}
	return ret;
}

int ccci_hif_send_skb(unsigned char md_id, unsigned int path_flag,
		      unsigned char tx_qno, struct sk_buff *skb,
		      unsigned char from_pool, unsigned char blocking)
{
	char hif_id;
	int ret = 0;
	enum hif_path_type pflag = HIF_PATH_CTRL;

	while (pflag < HIF_PATH_MAX) {
		if ((1 << pflag) & path_flag)
			hif_id =  ccci_hif_path[md_id][pflag];
		else
			hif_id = -1;

		switch (hif_id) {
		case HIF_ID_CLDMA_PCIE:
		case HIF_ID_CLDMA0_PCIE:
			ret = ccci_cldma_hif_send_skb(md_id, hif_id,
						      tx_qno, skb,
						      from_pool, blocking);
			break;
		default:
			break;
		}
		if (ret != 0) {
			MTK_ERR_LOG(TAG,
				    "failed to send packet, hif_id = %d\n",
				    hif_id);
			break;
		}
		pflag++;
	}
	return ret;
}

int ccci_hif_write_room(unsigned char md_id, unsigned char path_id,
			unsigned char qno)
{
	int ret = 0;
	unsigned char hif_id = ccci_hif_path[md_id][path_id];

	switch (hif_id) {
	case HIF_ID_CLDMA_PCIE:
	case HIF_ID_CLDMA0_PCIE:
		ret = ccci_cldma_write_room(md_id, hif_id, qno);
		break;
	default:
		break;
	}
	return ret;
}

int ccci_hif_ask_more_request(unsigned char md_id,
			      unsigned int path_flag, unsigned char rx_qno)
{
	char hif_id;

	int ret = 0;

	enum hif_path_type pflag = HIF_PATH_CTRL;

	while (pflag < HIF_PATH_MAX) {
		if ((1 << pflag) & path_flag)
			hif_id =  ccci_hif_path[md_id][pflag];
		else
			hif_id = -1;

		switch (hif_id) {
		case HIF_ID_CLDMA_PCIE:
		case HIF_ID_CLDMA0_PCIE:
		default:
			break;
		}
		if (ret != 0) {
			MTK_ERR_LOG(TAG,
				    "failed to ask more request, hif_id = %d\n",
				    hif_id);
			break;
		}
		pflag++;
	}

	return ret;
}

int ccci_hif_dump_status(unsigned char md_id, unsigned int path_flag,
			 enum modem_dump_flag dump_flag, void *data, int length)
{
	char hif_id;

	int ret = 0;

	enum hif_path_type pflag = HIF_PATH_CTRL;

	while (pflag < HIF_PATH_MAX) {
		if ((1 << pflag) & path_flag)
			hif_id =  ccci_hif_path[md_id][pflag];
		else
			hif_id = -1;

		switch (hif_id) {
		case HIF_ID_CLDMA_PCIE:
		case HIF_ID_CLDMA0_PCIE:
			ret = ccci_cldma_hif_dump_status(md_id,
							 hif_id, dump_flag,
							 data, length);
			break;
		default:
			break;
		}
		if (ret != 0) {
			MTK_ERR_LOG(TAG,
				    "failed to dump status, hif_id = %d\n",
				    hif_id);
			break;
		}
		pflag++;
	}

	return ret;
}

int ccci_hif_start(unsigned char md_id, unsigned int path_flag)
{
	char hif_id;
	int ret = 0;
	enum hif_path_type pflag = HIF_PATH_CTRL;

	while (pflag < HIF_PATH_MAX) {
		if ((1 << pflag) & path_flag)
			hif_id =  ccci_hif_path[md_id][pflag];
		else
			hif_id = -1;

		switch (hif_id) {
		case HIF_ID_CLDMA_PCIE:
		case HIF_ID_CLDMA0_PCIE:
			ret = ccci_cldma_hif_start(md_id, hif_id);
			break;
		default:
			break;
		}
		if (ret != 0) {
			MTK_ERR_LOG(TAG,
				    "failed to start hif, hif_id = %d\n",
				    hif_id);
			break;
		}
		pflag++;
	}

	return ret;
}

int ccci_hif_stop(unsigned char md_id, unsigned int path_flag)
{
	char hif_id;
	int ret = 0;
	enum hif_path_type pflag = HIF_PATH_CTRL;

	while (pflag < HIF_PATH_MAX) {
		if ((1 << pflag) & path_flag)
			hif_id =  ccci_hif_path[md_id][pflag];
		else
			hif_id = -1;

		switch (hif_id) {
		case HIF_ID_CLDMA_PCIE:
		case HIF_ID_CLDMA0_PCIE:
			ccci_cldma_hif_stop(md_id, hif_id);
		default:
			break;
		}
		if (ret != 0) {
			MTK_ERR_LOG(TAG,
				    "failed to stop hif, hif_id = %d\n",
				    hif_id);
			break;
		}

		pflag++;
	}

	return ret;
}

void ccci_hif_reset(u8 md_id, unsigned int path_flag, char is_hw)
{
	char hif_id;

	enum hif_path_type pflag = HIF_PATH_CTRL;

	while (pflag < HIF_PATH_MAX) {
		if ((1 << pflag) & path_flag)
			hif_id = ccci_hif_path[md_id][pflag];
		else
			hif_id = -1;

		switch (hif_id) {
		case HIF_ID_CLDMA_PCIE:
		case HIF_ID_CLDMA0_PCIE:
			ccci_cldma_hif_reset(md_id, hif_id, is_hw);
			break;
		default:
			break;
		}
		pflag++;
	}
}

int ccci_hif_exception(unsigned char md_id,
		       unsigned int path_flag, enum hif_ex_stage stage)
{
	char hif_id;
	int ret = 0;
	enum hif_path_type pflag = HIF_PATH_CTRL;

	while (pflag < HIF_PATH_MAX) {
		if ((1 << pflag) & path_flag)
			hif_id = ccci_hif_path[md_id][pflag];
		else
			hif_id = -1;

		switch (hif_id) {
		case HIF_ID_CLDMA_PCIE:
		case HIF_ID_CLDMA0_PCIE:
			ret = ccci_cldma_exception(md_id, hif_id, stage);
			break;
		default:
			break;
		}
		if (ret != 0) {
			MTK_ERR_LOG(TAG,
				    "failed to process hif exception, hif_id = %d\n",
				    hif_id);
			break;
		}
		pflag++;
	}

	return ret;
}

int ccci_hif_ex_handshake(unsigned char md_id, unsigned int hif_id,
			  enum hif_ex_stage stage)
{
	int ret = 0;

	switch (hif_id) {
	case HIF_ID_PCIE:
		ret = ccci_mhccif_ex_handshake(md_id, hif_id, stage);
		break;
	default:
		break;
	}
	return ret;
}

int ccci_hif_get_hw_info(unsigned char md_id, unsigned int path_flag,
			 struct mtk_pci_dev *dev_ptr)
{
	char hif_id;
	void *ret = NULL;
	enum hif_path_type pflag = HIF_PATH_CTRL;

	while (pflag < HIF_PATH_MAX) {
		if ((1 << pflag) & path_flag)
			hif_id = ccci_hif_path[md_id][pflag];
		else
			hif_id = -1;

		switch (hif_id) {
		case HIF_ID_CLDMA_PCIE:
		case HIF_ID_CLDMA0_PCIE:
			ret = ccci_cldma_get_hw_info(md_id, hif_id, dev_ptr);
			break;
		case HIF_ID_PCIE:
			ret = ccci_mhccif_get_hw_info(md_id, hif_id, dev_ptr);
			break;
		default:
			break;
		}
		if (!ret) {
			MTK_ERR_LOG(TAG,
				    "failed to get hw info, hif_id = %d\n",
				    hif_id);
			return -1;
		}
		pflag++;
	}

	return 0;
}

void *get_rt_header(unsigned char md_id, unsigned int path_flag, int tx_ch,
		    int packet_size, unsigned int txqno, int skb_from_pool)
{
	char hif_id;
	void *ret = NULL;
	enum hif_path_type pflag = HIF_PATH_CTRL;

	while (pflag < HIF_PATH_MAX) {
		if ((1 << pflag) & path_flag)
			hif_id = ccci_hif_path[md_id][pflag];
		else
			hif_id = -1;

		switch (hif_id) {
		case HIF_ID_CLDMA_PCIE:
			ret = cldma_hif_fill_rt_header(md_id,
						       hif_id, packet_size,
						       tx_ch, txqno);
			break;
		default:
			break;
		}
		if (!ret) {
			MTK_WARN_LOG(TAG,
				     "warning: get runtime header, hif_id = %d\n",
				     hif_id);
			break;
		}
		pflag++;
	}

	return ret;
}

unsigned int ccci_hif_get_event_id(unsigned char md_id, unsigned int hif_id)
{
	unsigned int ret = 0;

	switch (hif_id) {
	case HIF_ID_CLDMA_PCIE:
		break;
	case HIF_ID_PCIE:
		ret = ccci_mhccif_get_int_id(md_id, hif_id);
		break;
	default:
		break;
	}
	return ret;
}

void ccci_hif_uninit(unsigned char md_id, unsigned int path_flag)
{
	char hif_id;
	enum hif_path_type pflag = HIF_PATH_CTRL;

	while (pflag < HIF_PATH_MAX) {
		if ((1 << pflag) & path_flag)
			hif_id = ccci_hif_path[md_id][pflag];
		else
			hif_id = -1;

		switch (hif_id) {
		case HIF_ID_CLDMA_PCIE:
		case HIF_ID_CLDMA0_PCIE:
			cldma_hif_exit(md_id, hif_id);
			break;
		case HIF_ID_PCIE:
			ccci_mhccif_hif_exit(md_id, hif_id);
			break;
		default:
			break;
		}
		pflag++;
	}
}
