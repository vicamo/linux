// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#include "ccci_driver.h"
#include "ccci_driver_cldma.h"
#include "../../mtk_pci_ext.h"

#define TAG	"DRV_CLDMA"

void clear_ip_busy(struct ccci_hw_ctrl *hw_ctrl)
{
	struct cldma_hw_info *hw_info =
		(struct cldma_hw_info *)hw_ctrl->private;

	/* clear IP busy register wake up cpu case */
	iowrite32((ioread32(hw_info->cldma_ap_pdn_base + REG_CLDMA_IP_BUSY) | 0x1),
		  hw_info->cldma_ap_pdn_base + REG_CLDMA_IP_BUSY);
}

void cldma_hw_reg_restore(struct ccci_hw_ctrl *hw_ctrl)
{
	struct cldma_hw_info *hw_info =
		(struct cldma_hw_info *)hw_ctrl->private;

	if (hw_info->hw_mode == MODE_BIT_64)
		iowrite32((ioread32(hw_info->cldma_ap_pdn_base + REG_CLDMA_UL_CFG) &
			  (~(0x7 << 5))) | (0x4 << 5),
			  hw_info->cldma_ap_pdn_base + REG_CLDMA_UL_CFG);
	else if (hw_info->hw_mode == MODE_BIT_40)
		iowrite32((ioread32(hw_info->cldma_ap_pdn_base + REG_CLDMA_UL_CFG) &
			  (~(0x7 << 5))) | (0x2 << 5),
			  hw_info->cldma_ap_pdn_base + REG_CLDMA_UL_CFG);
	else if (hw_info->hw_mode == MODE_BIT_36)
		iowrite32((ioread32(hw_info->cldma_ap_pdn_base + REG_CLDMA_UL_CFG) &
			  (~(0x7 << 5))) | (0x1 << 5),
			  hw_info->cldma_ap_pdn_base + REG_CLDMA_UL_CFG);

	iowrite32(1, hw_info->cldma_ap_pdn_base + REG_CLDMA_UL_DUMMY_0);
	iowrite32(1, hw_info->cldma_ap_pdn_base + REG_CLDMA_SO_DUMMY_0);
}

void cldma_hw_start_queue(struct ccci_hw_ctrl *hw_ctrl,
			  u8 qno, unsigned char tx_rx)
{
	struct cldma_hw_info *hw_info =
		(struct cldma_hw_info *)hw_ctrl->private;

	if (!tx_rx) {
		if (qno == 0xff)
			iowrite32(TXRX_STATUS_BITMASK,
				  hw_info->cldma_ap_pdn_base + REG_CLDMA_UL_START_CMD);
		else
			iowrite32(1 << qno,
				  hw_info->cldma_ap_pdn_base + REG_CLDMA_UL_START_CMD);
	} else {
		if (qno == 0xff)
			iowrite32(TXRX_STATUS_BITMASK,
				  hw_info->cldma_ap_pdn_base + REG_CLDMA_SO_START_CMD);
		else
			iowrite32(1 << qno,
				  hw_info->cldma_ap_pdn_base + REG_CLDMA_SO_START_CMD);
	}
}

void cldma_hw_start(struct ccci_hw_ctrl *hw_ctrl)
{
	struct cldma_hw_info *hw_info =
		(struct cldma_hw_info *)hw_ctrl->private;

	/* unmask txrx interrupt */
	iowrite32(TXRX_STATUS_BITMASK,
		  hw_info->cldma_ap_pdn_base + REG_CLDMA_L2TIMCR0);
	iowrite32(TXRX_STATUS_BITMASK,
		  hw_info->cldma_ap_ao_base + REG_CLDMA_L2RIMCR0);
	/* unmask empty queue interrupt */
	iowrite32(EMPTY_STATUS_BITMASK,
		  hw_info->cldma_ap_pdn_base + REG_CLDMA_L2TIMCR0);
	iowrite32(EMPTY_STATUS_BITMASK,
		  hw_info->cldma_ap_ao_base + REG_CLDMA_L2RIMCR0);
}

void cldma_hw_reset(struct ccci_hw_ctrl *hw_ctrl)
{
	struct cldma_hw_info *hw_info =
		(struct cldma_hw_info *)hw_ctrl->private;
	struct mtk_pci_dev *mtk_dev = hw_ctrl->mtk_dev;

	if (!mtk_dev || !hw_info)
		return;
	if (hw_info->hw_id == HIF_ID_CLDMA_PCIE) {
		iowrite32(ioread32((void *)mtk_dev->base_addr.infracfg_ao_base +
				   REG_INFRA_RST4_SET) | 1 << 20,
			  mtk_dev->base_addr.infracfg_ao_base + REG_INFRA_RST4_SET);
		iowrite32(ioread32((void *)mtk_dev->base_addr.infracfg_ao_base +
				   REG_INFRA_RST2_SET) | 1 << 18,
			  mtk_dev->base_addr.infracfg_ao_base + REG_INFRA_RST2_SET);
		udelay(1);
		iowrite32(ioread32((void *)mtk_dev->base_addr.infracfg_ao_base +
				   REG_INFRA_RST4_CLR) | 1 << 20,
			  mtk_dev->base_addr.infracfg_ao_base + REG_INFRA_RST4_CLR);
		iowrite32(ioread32((void *)mtk_dev->base_addr.infracfg_ao_base +
				   REG_INFRA_RST2_CLR) | 1 << 18,
			  mtk_dev->base_addr.infracfg_ao_base + REG_INFRA_RST2_CLR);
	}
}

int cldma_hw_pd_check(struct ccci_hw_ctrl *hw_ctrl,
		      unsigned char qno)
{
	struct cldma_hw_info *hw_info =
		(struct cldma_hw_info *)hw_ctrl->private;

	u32 start_addr_l = ioread32(hw_info->cldma_ap_pdn_base +
				    REG_CLDMA_UL_START_ADDRL_0 + qno * 8);
	u32 start_addr_h = ioread32(hw_info->cldma_ap_pdn_base +
				    REG_CLDMA_UL_START_ADDRL_0 + qno * 8 + 4);

	return (start_addr_l != 0 || start_addr_h != 0) ? 0 : -1;
}

//0 tx,1 rx
void cldma_hw_set_start_address(struct ccci_hw_ctrl *hw_ctrl,
				unsigned char qno, u64 address, unsigned char rx_tx)
{
	struct cldma_hw_info *hw_info =
		(struct cldma_hw_info *)hw_ctrl->private;

	if (!rx_tx) {
		W_CLDMA_QSAR32L(((hw_info->cldma_ap_pdn_base) +
			REG_CLDMA_UL_START_ADDRL_0), (qno), (address));
		W_CLDMA_QSAR32H(((hw_info->cldma_ap_pdn_base) +
			REG_CLDMA_UL_START_ADDRL_0), (qno), (address));
	} else {
		W_CLDMA_QSAR32L(((hw_info->cldma_ap_ao_base) +
			REG_CLDMA_SO_START_ADDRL_0), (qno), (address));
		W_CLDMA_QSAR32H(((hw_info->cldma_ap_ao_base) +
			REG_CLDMA_SO_START_ADDRL_0), (qno), (address));
	}
}

int cldma_hw_resume_queue(struct ccci_hw_ctrl *hw_ctrl,
			  unsigned char qno, unsigned char tx_rx)
{
	struct cldma_hw_info *hw_info =
		(struct cldma_hw_info *)hw_ctrl->private;

	if (!tx_rx)
		iowrite32(1 << qno,
			  hw_info->cldma_ap_pdn_base + REG_CLDMA_UL_RESUME_CMD);
	else
		iowrite32(1 << qno,
			  hw_info->cldma_ap_pdn_base + REG_CLDMA_SO_RESUME_CMD);

	return 0;
}

unsigned int cldma_hw_queue_isactive(struct ccci_hw_ctrl *hw_ctrl,
				     unsigned char qno, unsigned char tx_rx)
{
	struct cldma_hw_info *hw_info =
		(struct cldma_hw_info *)hw_ctrl->private;

	if (!tx_rx) {
		if (qno == 0xFF)
			return ioread32(hw_info->cldma_ap_pdn_base +
					REG_CLDMA_UL_STATUS);
		else
			return (ioread32(hw_info->cldma_ap_pdn_base +
					 REG_CLDMA_UL_STATUS) & (1 << qno)) ? 1 : 0;
	} else {
		if (qno == 0xFF)
			return ioread32(hw_info->cldma_ap_ao_base +
					REG_CLDMA_SO_STATUS);
		else
			return (ioread32(hw_info->cldma_ap_ao_base +
					 REG_CLDMA_SO_STATUS) & (1 << qno)) ? 1 : 0;
	}
}

unsigned int cldma_hw_queue_ismask(struct ccci_hw_ctrl *hw_ctrl,
				   unsigned char qno, unsigned char tx_rx)
{
	struct cldma_hw_info *hw_info =
		(struct cldma_hw_info *)hw_ctrl->private;

	if (!tx_rx)
		return ioread32(hw_info->cldma_ap_pdn_base +
				REG_CLDMA_L2TIMR0) & (1 << qno);
	else
		return ioread32(hw_info->cldma_ap_ao_base +
				REG_CLDMA_L2RIMR0) & (1 << qno);
}

unsigned int cldma_hw_tx_done(struct ccci_hw_ctrl *hw_ctrl,
			      unsigned int bitmask)
{
	struct cldma_hw_info *hw_info =
		(struct cldma_hw_info *)hw_ctrl->private;
	unsigned int ch_id;

	ch_id = ioread32(hw_info->cldma_ap_pdn_base +
			 REG_CLDMA_L2TISAR0) & bitmask;
	/* ack interrupt */
	iowrite32(ch_id, hw_info->cldma_ap_pdn_base + REG_CLDMA_L2TISAR0);

	ioread32(hw_info->cldma_ap_pdn_base + REG_CLDMA_L2TISAR0);

	return ch_id;
}

unsigned int cldma_hw_rx_done(struct ccci_hw_ctrl *hw_ctrl,
			      unsigned int bitmask)
{
	struct cldma_hw_info *hw_info =
		(struct cldma_hw_info *)hw_ctrl->private;
	unsigned int ch_id;

	ch_id = ioread32(hw_info->cldma_ap_pdn_base +
			 REG_CLDMA_L2RISAR0) & bitmask;
	/* ack interrupt */
	iowrite32(ch_id, hw_info->cldma_ap_pdn_base + REG_CLDMA_L2RISAR0);

	ioread32(hw_info->cldma_ap_pdn_base + REG_CLDMA_L2RISAR0);
	return ch_id;
}

unsigned int cldma_hw_int_status(struct ccci_hw_ctrl *hw_ctrl,
				 unsigned int bitmask, unsigned char tx_rx)
{
	struct cldma_hw_info *hw_info =
		(struct cldma_hw_info *)hw_ctrl->private;
	unsigned int int_status;

	if (!tx_rx)
		int_status = ioread32(hw_info->cldma_ap_pdn_base +
				      REG_CLDMA_L2TISAR0) & bitmask;
	else
		int_status = ioread32(hw_info->cldma_ap_pdn_base +
				      REG_CLDMA_L2RISAR0) & bitmask;
	return int_status;
}

int cldma_hw_mask_txrxirq(struct ccci_hw_ctrl *hw_ctrl,
			  unsigned char qno, unsigned char tx_rx)
{
	struct cldma_hw_info *hw_info =
		(struct cldma_hw_info *)hw_ctrl->private;

	if (!tx_rx) {
		if (qno != 0xFF)
			iowrite32(1 << qno,
				  hw_info->cldma_ap_pdn_base + REG_CLDMA_L2TIMSR0);
		else
			iowrite32(0xFF,
				  hw_info->cldma_ap_pdn_base + REG_CLDMA_L2TIMSR0);
	} else {
		if (qno != 0xFF)
			iowrite32(1 << qno,
				  hw_info->cldma_ap_ao_base + REG_CLDMA_L2RIMSR0);
		else
			iowrite32(0xFF,
				  hw_info->cldma_ap_ao_base + REG_CLDMA_L2RIMSR0);
	}
	return 0;
}

int cldma_hw_mask_eqirq(struct ccci_hw_ctrl *hw_ctrl,
			unsigned char qno, unsigned char tx_rx)
{
	struct cldma_hw_info *hw_info =
		(struct cldma_hw_info *)hw_ctrl->private;

	if (!tx_rx) {
		if (qno != 0xFF)
			iowrite32((1 << qno) << EQ_STA_BIT_OFFSET,
				  hw_info->cldma_ap_pdn_base + REG_CLDMA_L2TIMSR0);
		else
			iowrite32(0xFF << EQ_STA_BIT_OFFSET,
				  hw_info->cldma_ap_pdn_base + REG_CLDMA_L2TIMSR0);
	} else {
		if (qno != 0xFF)
			iowrite32((1 << qno) << EQ_STA_BIT_OFFSET,
				  hw_info->cldma_ap_ao_base + REG_CLDMA_L2RIMSR0);
		else
			iowrite32(0xFF << EQ_STA_BIT_OFFSET,
				  hw_info->cldma_ap_ao_base + REG_CLDMA_L2RIMSR0);
	}
	return 0;
}

int cldma_hw_dismask_txrxirq(struct ccci_hw_ctrl *hw_ctrl,
			     unsigned char qno, unsigned char tx_rx)
{
	struct cldma_hw_info *hw_info =
		(struct cldma_hw_info *)hw_ctrl->private;

	if (!tx_rx) {
		if (qno != 0xFF)
			iowrite32(1 << qno,
				  hw_info->cldma_ap_pdn_base + REG_CLDMA_L2TIMCR0);
		else
			iowrite32(0xFF,
				  hw_info->cldma_ap_pdn_base + REG_CLDMA_L2TIMCR0);
	} else {
		if (qno != 0xFF)
			iowrite32(1 << qno,
				  hw_info->cldma_ap_ao_base + REG_CLDMA_L2RIMCR0);
		else
			iowrite32(0xFF,
				  hw_info->cldma_ap_ao_base + REG_CLDMA_L2RIMCR0);
	}
	return 0;
}

int cldma_hw_dismask_eqirq(struct ccci_hw_ctrl *hw_ctrl,
			   unsigned char qno, unsigned char tx_rx)
{
	struct cldma_hw_info *hw_info =
		(struct cldma_hw_info *)hw_ctrl->private;

	if (!tx_rx) {
		if (qno != 0xFF)
			iowrite32((1 << qno) << EQ_STA_BIT_OFFSET,
				  hw_info->cldma_ap_pdn_base + REG_CLDMA_L2TIMCR0);
		else
			iowrite32(0xFF << EQ_STA_BIT_OFFSET,
				  hw_info->cldma_ap_pdn_base + REG_CLDMA_L2TIMCR0);
	} else {
		if (qno != 0xFF)
			iowrite32((1 << qno) << EQ_STA_BIT_OFFSET,
				  hw_info->cldma_ap_ao_base + REG_CLDMA_L2RIMCR0);
		else
			iowrite32(0xFF << EQ_STA_BIT_OFFSET,
				  hw_info->cldma_ap_ao_base + REG_CLDMA_L2RIMCR0);
	}
	return 0;
}

void cldma_hw_init(struct ccci_hw_ctrl *hw_ctrl)
{
	struct cldma_hw_info *hw_info =
		(struct cldma_hw_info *)hw_ctrl->private;

	/* set CLDMA to 64 bit mode GPD/BD */
	if (hw_info->hw_mode == MODE_BIT_64) {
		iowrite32((ioread32(hw_info->cldma_ap_pdn_base + REG_CLDMA_UL_CFG) &
			  (~(0x7 << 5))) | (0x4 << 5),
			  hw_info->cldma_ap_pdn_base + REG_CLDMA_UL_CFG);
		iowrite32((ioread32(hw_info->cldma_ap_ao_base + REG_CLDMA_SO_CFG) &
			   (~(0x7 << 10))) | (0x4 << 10),
			  hw_info->cldma_ap_ao_base + REG_CLDMA_SO_CFG);
	} else if (hw_info->hw_mode == MODE_BIT_40) {
		iowrite32((ioread32(hw_info->cldma_ap_pdn_base + REG_CLDMA_UL_CFG) &
			   (~(0x7 << 5))) | (0x2 << 5),
			  hw_info->cldma_ap_pdn_base + REG_CLDMA_UL_CFG);
		iowrite32((ioread32(hw_info->cldma_ap_ao_base + REG_CLDMA_SO_CFG) &
			   (~(0x7 << 10))) | (0x2 << 10),
			  hw_info->cldma_ap_ao_base + REG_CLDMA_SO_CFG);
	} else if (hw_info->hw_mode == MODE_BIT_36) {
		iowrite32((ioread32(hw_info->cldma_ap_pdn_base + REG_CLDMA_UL_CFG) &
			   (~(0x7 << 5))) | (0x1 << 5),
			  hw_info->cldma_ap_pdn_base + REG_CLDMA_UL_CFG);
		iowrite32((ioread32(hw_info->cldma_ap_ao_base + REG_CLDMA_SO_CFG) &
			   (~(0x7 << 10))) | (0x1 << 10),
			  hw_info->cldma_ap_ao_base + REG_CLDMA_SO_CFG);
	}
	iowrite32(ioread32(hw_info->cldma_ap_ao_base + REG_CLDMA_SO_CFG) | (0x1 << 2),
		  hw_info->cldma_ap_ao_base + REG_CLDMA_SO_CFG);

	/* enable interrupt */
	iowrite32(0x00, hw_info->cldma_ap_ao_base + REG_CLDMA_INT_MASK);
	/* mask wakeup signal */
	iowrite32(0x4, hw_info->cldma_ap_ao_base + REG_CLDMA_BUSY_MASK);
	/* disable TX and RX invalid address check */
	iowrite32(1, hw_info->cldma_ap_pdn_base + REG_CLDMA_UL_DUMMY_0);
	iowrite32(1, hw_info->cldma_ap_pdn_base + REG_CLDMA_SO_DUMMY_0);
}

void cldma_hw_stop_queue(struct ccci_hw_ctrl *hw_ctrl,
			 u8 qno, unsigned char rx_tx)
{
	struct cldma_hw_info *hw_info =
		(struct cldma_hw_info *)hw_ctrl->private;

	if (!rx_tx) {
		if (qno != 0xFF)
			iowrite32(1 << qno,
				  hw_info->cldma_ap_pdn_base + REG_CLDMA_UL_STOP_CMD);
		else
			iowrite32(qno,
				  hw_info->cldma_ap_pdn_base + REG_CLDMA_UL_STOP_CMD);
	} else {
		if (qno != 0xFF)
			iowrite32(1 << qno,
				  hw_info->cldma_ap_pdn_base + REG_CLDMA_SO_STOP_CMD);
		else
			iowrite32(qno,
				  hw_info->cldma_ap_pdn_base + REG_CLDMA_SO_STOP_CMD);
	}
}

void cldma_hw_stop(struct ccci_hw_ctrl *hw_ctrl, unsigned char rx_tx)
{
	struct cldma_hw_info *hw_info =
		(struct cldma_hw_info *)hw_ctrl->private;

	if (!rx_tx) {
		iowrite32(TXRX_STATUS_BITMASK,
			  hw_info->cldma_ap_pdn_base + REG_CLDMA_L2TIMSR0);
		iowrite32(EMPTY_STATUS_BITMASK,
			  hw_info->cldma_ap_pdn_base + REG_CLDMA_L2TIMSR0);
	} else {
		iowrite32(TXRX_STATUS_BITMASK,
			  hw_info->cldma_ap_ao_base + REG_CLDMA_L2RIMSR0);
		iowrite32(EMPTY_STATUS_BITMASK,
			  hw_info->cldma_ap_ao_base + REG_CLDMA_L2RIMSR0);
	}
}

void cldma_hw_dump(struct ccci_hw_ctrl *hw_ctrl)
{
	struct cldma_hw_info *hw_info =
		(struct cldma_hw_info *)hw_ctrl->private;

	MTK_DBG(hw_ctrl->mtk_dev->pdev, TAG, "CLDMA %d DEBUG DUMP -- LEFT\n", hw_info->hw_id);
	MTK_ERR(hw_ctrl->mtk_dev->pdev, TAG, "dump AP CLDMA INDMA PD Register Address:%x\n",
		hw_info->cldma_phy_pd_base + REG_CLDMA_UL_START_ADDRL_0);
	ccci_util_mem_dump(0, CCCI_DUMP_MEM_DUMP,
			   hw_info->cldma_ap_pdn_base +
			   REG_CLDMA_UL_START_ADDRL_0, 0x210 + 4);
	MTK_ERR(hw_ctrl->mtk_dev->pdev, TAG, "dump AP CLDMA OUTDMA PD Register Address: %x\n",
		hw_info->cldma_phy_pd_base + REG_CLDMA_SO_ERROR);
	ccci_util_mem_dump(0, CCCI_DUMP_MEM_DUMP,
			   hw_info->cldma_ap_pdn_base + REG_CLDMA_SO_ERROR, 0xC4 + 4);
	MTK_ERR(hw_ctrl->mtk_dev->pdev, TAG, "dump AP CLDMA OUTDMA AO Register Address: %x\n",
		hw_info->cldma_phy_ao_base + REG_CLDMA_SO_CFG);
	ccci_util_mem_dump(0, CCCI_DUMP_MEM_DUMP,
			   hw_info->cldma_ap_ao_base + REG_CLDMA_SO_CFG, 0x19C + 4);
	MTK_ERR(hw_ctrl->mtk_dev->pdev, TAG, "dump AP CLDMA AO MISC Register Address: %x\n",
		hw_info->cldma_phy_ao_base + REG_CLDMA_L2RIMR0);
	ccci_util_mem_dump(0, CCCI_DUMP_MEM_DUMP,
			   hw_info->cldma_ap_ao_base + REG_CLDMA_L2RIMR0, 0x1D8 + 4);
	MTK_ERR(hw_ctrl->mtk_dev->pdev, TAG, "dump AP CLDMA PD MISC Register Address: %x\n",
		hw_info->cldma_phy_pd_base + REG_CLDMA_L2TISAR0);
	ccci_util_mem_dump(0, CCCI_DUMP_MEM_DUMP,
			   hw_info->cldma_ap_pdn_base + REG_CLDMA_L2TISAR0, 0xD4 + 4);
	MTK_DBG(hw_ctrl->mtk_dev->pdev, TAG, "CLDMA %d DEBUG DUMP -- RIGHT\n", hw_info->hw_id);
	MTK_ERR(hw_ctrl->mtk_dev->pdev, TAG, "dump AP CLDMA INDMA PD Register Address:%x\n",
		hw_info->cldma_phy_pd_base + RIGHT_CLDMA_OFFSET + REG_CLDMA_UL_START_ADDRL_0);
	ccci_util_mem_dump(0, CCCI_DUMP_MEM_DUMP,
			   hw_info->cldma_ap_pdn_base + RIGHT_CLDMA_OFFSET +
			   REG_CLDMA_UL_START_ADDRL_0, 0x210 + 4);
	MTK_ERR(hw_ctrl->mtk_dev->pdev, TAG, "dump AP CLDMA OUTDMA PD Register Address: %x\n",
		hw_info->cldma_phy_pd_base + RIGHT_CLDMA_OFFSET + REG_CLDMA_SO_ERROR);
	ccci_util_mem_dump(0, CCCI_DUMP_MEM_DUMP,
			   hw_info->cldma_ap_pdn_base + RIGHT_CLDMA_OFFSET + REG_CLDMA_SO_ERROR,
			   0xC4 + 4);
	MTK_ERR(hw_ctrl->mtk_dev->pdev, TAG, "dump AP CLDMA OUTDMA AO Register Address: %x\n",
		hw_info->cldma_phy_ao_base + RIGHT_CLDMA_OFFSET + REG_CLDMA_SO_CFG);
	ccci_util_mem_dump(0, CCCI_DUMP_MEM_DUMP,
			   hw_info->cldma_ap_ao_base + RIGHT_CLDMA_OFFSET + REG_CLDMA_SO_CFG,
			   0x19C + 4);
	MTK_ERR(hw_ctrl->mtk_dev->pdev, TAG, "dump AP CLDMA AO MISC Register Address: %x\n",
		hw_info->cldma_phy_ao_base + RIGHT_CLDMA_OFFSET + REG_CLDMA_L2RIMR0);
	ccci_util_mem_dump(0, CCCI_DUMP_MEM_DUMP,
			   hw_info->cldma_ap_ao_base + RIGHT_CLDMA_OFFSET + REG_CLDMA_L2RIMR0,
			   0x1D8 + 4);
	MTK_ERR(hw_ctrl->mtk_dev->pdev, TAG, "dump AP CLDMA PD MISC Register Address: %x\n",
		hw_info->cldma_phy_pd_base + RIGHT_CLDMA_OFFSET + REG_CLDMA_L2TISAR0);
	ccci_util_mem_dump(0, CCCI_DUMP_MEM_DUMP,
			   hw_info->cldma_ap_pdn_base + RIGHT_CLDMA_OFFSET + REG_CLDMA_L2TISAR0,
			   0xD4 + 4);
}
