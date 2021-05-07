// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#include <linux/acpi.h>
#include <linux/list.h>
#include <linux/syscore_ops.h>

#include "ccci_common.h"
#include "ccci_core.h"
#include "ccci_debug.h"
#include "md_sys1_platform.h"
#include "modem_sys.h"
#include "modem_sys_1.h"
#include "ccci_modem.h"
#include "../hif/ccci_hw_driver/ccci_driver.h"
#include "../hif/ccci_hw_driver/ccci_driver_cldma.h"
#include "../hif/ccci_hif.h"
#include "../hif/ccci_hif_cldma.h"
#include "../fsm/ccci_fsm_internal.h"
#include "../port/ccci_port.h"
#include "../port/port_proxy.h"
#include "../ccmni/ccmni.h"
#include "../mhccif/mhccif_reg.h"
#include "../mtk_pci_rescan.h"

#define TAG "CCCI_SYS1"

static void dump_runtime_rawdata(unsigned char *start, int length)
{
	int i;
	u32 *tmp_ptr;

	tmp_ptr = (u32 *)start;
	MTK_PR_DBG(TAG, "dump runtime data start\n");
	for (i = 0; i < (length / 32); i++) {
		MTK_PR_DBG(TAG, "0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x\n",
			   (u32)*tmp_ptr, (u32)*(tmp_ptr + 1), (u32)*(tmp_ptr + 2),
			   (u32)*(tmp_ptr + 3), (u32)*(tmp_ptr + 4), (u32)*(tmp_ptr + 5),
			   (u32)*(tmp_ptr + 6), (u32)*(tmp_ptr + 7));
		tmp_ptr += 8;
	}
	MTK_PR_DBG(TAG, "dump runtime data end\n");
}

static void ex_enable_irq(struct ccci_modem *md)
{
	struct md_sys1_info *md_info = (struct md_sys1_info *)md->private_data;

	if (atomic_cmpxchg(&md_info->md_ex_irq_enabled, 0, 1) == 0) {
		enable_irq(md_info->md_ex_irq_id);
		MTK_DBG(md->mtk_dev->pdev, TAG, "enable ex irq\n");
	}
}

static int pcie_mhccif_isr(void *data)
{
	struct ccci_modem *md = (struct ccci_modem *)data;
	struct md_sys1_info *md_info = (struct md_sys1_info *)md->private_data;
	unsigned int hif_id = GET_HIF_ID(md->index, HIF_PATH_EX);//EX HIF
	struct ccci_fsm_ctl *ctl = fsm_get_entity_by_md_id(md->index);
	struct mtk_pci_dev *mtk_dev = (struct mtk_pci_dev *)md->mtk_dev;
	unsigned long flags;
	unsigned int int_sta;

	if (unlikely(!ctl)) {
		MTK_ERR(mtk_dev->pdev, TAG, "Invalid Arguments. ccci_fsm_ctl is null");
		return -EINVAL;
	}

	spin_lock_irqsave(&md_info->exp_spinlock, flags);
	int_sta = ccci_hif_get_event_id(md->index, hif_id);
	md_info->exp_id |= int_sta;
	MTK_PR_INFO_RL(TAG, "mhccif = 0x%x, exp_id = 0x%x\n",
		       int_sta, md_info->exp_id);

	if (md_info->exp_id & (1 << PORT_ENUM_SIGNAL)) {
		md_info->exp_id &= ~(1 << PORT_ENUM_SIGNAL);
		if (ctl->curr_state == CCCI_FSM_INIT ||
		    ctl->curr_state == CCCI_FSM_PRE_STARTING ||
		    ctl->curr_state == CCCI_FSM_STOPPED)
			ccci_fsm_recv_md_interrupt(md->index, MD_IRQ_PORT_ENUM);
	}

	if (md_info->exp_id & (1 << EXP_ID_EXCEPTION_INIT)) {
		if (ctl->md_state == BOOT_WAITING_FOR_HS1 ||
		    ctl->md_state == BOOT_WAITING_FOR_HS2 ||
		    ctl->md_state == READY) {
			md_info->exp_id &= ~(1 << EXP_ID_EXCEPTION_INIT);
			ccci_fsm_recv_md_interrupt(md->index, MD_IRQ_CCIF_EX);
		}
	} else {
		/* start handshake if MD not assert */
		if (ctl->md_state == BOOT_WAITING_FOR_HS1) {
			if (md_info->exp_id & (1 << ASYNC_SAP_HK_SIGNAL)) {
				md_info->exp_id &= ~(1 << ASYNC_SAP_HK_SIGNAL);
				queue_work(md->core_sap.worker, &md->core_sap.core_work);
			}
			if (md_info->exp_id & (1 << ASYNC_MD_HK_SIGNAL)) {
				md_info->exp_id &= ~(1 << ASYNC_MD_HK_SIGNAL);
				queue_work(md->core_md.worker, &md->core_md.core_work);
			}
		}
	}

	spin_unlock_irqrestore(&md_info->exp_spinlock, flags);

	return 0;
}

static int ccci_rgu_get_pcie_dev_info(struct mtk_pci_dev *mtk_dev,
				      void __iomem **out)
{
	struct mtk_addr_base *pbase_addr;

	pbase_addr = &mtk_dev->base_addr;
	*out = pbase_addr->pcie_ext_reg_base + TOPRGU_CH_PCIE_IRQ_STA -
	       pbase_addr->pcie_dev_reg_trsl_addr;

	return 0;
}

static void clr_device_irq_via_pcie(struct mtk_pci_dev *mtk_dev)
{
	int err;
	void __iomem *rgu_pciesta_reg;

	err = ccci_rgu_get_pcie_dev_info(mtk_dev, &rgu_pciesta_reg);
	if (err) {
		MTK_ERR(mtk_dev->pdev, TAG, "Could not remap RGU regs\n");
		return;
	}

	/* clear RGU PCIe IRQ state */
	iowrite32(ioread32(rgu_pciesta_reg), rgu_pciesta_reg);
}

int remove_driver_f(struct mtk_pci_dev *mtk_dev)
{
	mtk_pcie_set_ext_int_mask(mtk_dev, SAP_RGU_INT, true);

	return 0;
}

int remove_driver_r(struct mtk_pci_dev *mtk_dev)
{
	return 0;
}

void mtk_clear_rgu_irq(struct mtk_pci_dev *mtk_dev)
{
	MTK_INFO(mtk_dev->pdev, TAG, "Clear RGU IRQ\n");
	/* clear L2 */
	clr_device_irq_via_pcie(mtk_dev);
	/* clear L1 */
	mtk_pcie_clr_ext_int_sts(mtk_dev, SAP_RGU_INT);
}

int mtk_acpi_fldr_func(struct mtk_pci_dev *mtk_dev)
{
	int ret = 0;
#ifdef CONFIG_ACPI
	struct device *dev = &mtk_dev->pdev->dev;
	struct acpi_buffer buffer = { ACPI_ALLOCATE_BUFFER, NULL };
	acpi_handle handle = NULL;
	acpi_status acpi_ret;

	if (acpi_disabled) {
		MTK_ERR(mtk_dev->pdev, TAG, "acpi function isn't enable\n");
		ret = -1;
	} else {
		handle = ACPI_HANDLE(dev);
		if (!handle) {
			MTK_INFO(mtk_dev->pdev, TAG, "acpi handle isn't found\n");
			ret = -1;
		} else {
			/* check if _RST method exists */
			if (acpi_has_method(handle,
					    "\\_SB.PC00.RP04.PXSX._RST")) {
				/* execute method */
				acpi_ret = acpi_evaluate_object(handle,
								"\\_SB.PC00.RP04.PXSX._RST",
								NULL, &buffer);
				if (ACPI_FAILURE(acpi_ret)) {
					MTK_INFO(mtk_dev->pdev, TAG, "_RST method fail: %s\n",
						 acpi_format_exception(acpi_ret));
					ret = -1;
				} else {
					MTK_INFO(mtk_dev->pdev, TAG,
						 "_RST Method execute successfully\n");
				}
			} else {
				MTK_ERR(mtk_dev->pdev, TAG, "_RST method isn't found\n");
				ret = -1;
			}
		}
	}
#else
	MTK_INFO(mtk_dev->pdev, TAG, "CONFIG ACPI isn't set to 'y'\n");
#endif
	return ret;
}

int mtk_acpi_pldr_func(struct mtk_pci_dev *mtk_dev)
{
	int ret = 0;
#ifdef CONFIG_ACPI
	struct device *dev = &mtk_dev->pdev->dev;
	struct acpi_buffer buffer = { ACPI_ALLOCATE_BUFFER, NULL };
	acpi_handle handle = NULL;
	acpi_status acpi_ret;

	if (acpi_disabled) {
		MTK_ERR(mtk_dev->pdev, TAG, "acpi function isn't enable\n");
		ret = -1;
	} else {
		handle = ACPI_HANDLE(dev);
		if (!handle) {
			MTK_INFO(mtk_dev->pdev, TAG, "acpi handle isn't found\n");
			ret = -1;
		} else {
			/* check if _OFF method exists */
			if (acpi_has_method(handle,
					    "\\_SB.PC00.RP04.PXP._OFF") &&
			    acpi_has_method(handle,
					    "\\_SB.PC00.RP04.PXP._ON")) {
				acpi_ret = acpi_evaluate_object(handle,
								"\\_SB.PC00.RP04.PXP._OFF",
								NULL, &buffer);
				if (ACPI_FAILURE(acpi_ret)) {
					MTK_INFO(mtk_dev->pdev, TAG, "The method fail: %s\n",
						 acpi_format_exception(acpi_ret));
					return -1;
				}

				MTK_INFO(mtk_dev->pdev, TAG, "_OFF method work successfully\n");

				msleep(500);
				acpi_ret = acpi_evaluate_object(handle,
								"\\_SB.PC00.RP04.PXP._ON",
								NULL, &buffer);
				if (ACPI_FAILURE(acpi_ret)) {
					MTK_INFO(mtk_dev->pdev, TAG, "The method fail: %s\n",
						 acpi_format_exception(acpi_ret));
					return -1;
				}

				MTK_INFO(mtk_dev->pdev, TAG, "_ON method work successfully\n");
			} else {
				MTK_ERR(mtk_dev->pdev, TAG,
					"pldr method isn't supported\n");
				ret = -1;
			}
		}
	}
#else
	MTK_INFO(mtk_dev->pdev, TAG, "CONFIG ACPI isn't set to 'y'\n");
#endif
	return ret;
}

static int reset_device_via_pmic(struct mtk_pci_dev *mtk_dev)
{
	struct ccci_modem *md;
	unsigned int val;

	md = (struct ccci_modem *)(mtk_dev->ccci_md);

	/*[27:26] 1:cold reset, 2: warm reset, others: cold reset */
	val = ccci_dummy_register_val_get(md, 0);
	MTK_INFO(mtk_dev->pdev, TAG, "PCI dummy register val = 0x%X\n", val);
	val >>= 26;
	val &= 0x03;

	switch (val) {
	case 1:
		MTK_INFO(mtk_dev->pdev, TAG, "Cold reset device by PLDR\n");
		mtk_acpi_pldr_func(mtk_dev);
		break;
	case 2:
		MTK_INFO(mtk_dev->pdev, TAG, "Warm reset device by FLDR\n");
		mtk_acpi_fldr_func(mtk_dev);
		break;
	default:
		/* fix me, cold reset */
		MTK_INFO(mtk_dev->pdev, TAG, "Unsupported reset request, val = %d\n", val);
		break;
	}

	return 0;
}

static void rgu_irq_work_fn(struct work_struct *work)
{
	struct mtk_pci_dev *mtk_dev;
	struct ccci_modem *modem;
	struct delayed_work *irq_work;

	irq_work = to_delayed_work(work);
	modem = container_of(irq_work, struct ccci_modem, rgu_irq_work);
	mtk_dev = (struct mtk_pci_dev *)modem->mtk_dev;

	msleep(20);
	reset_device_via_pmic(mtk_dev);
	if (!mtk_dev->hp_enable) {
		MTK_DBG(mtk_dev->pdev, TAG, "Re-Scan after RGU IRQ arrived\n");
		mtk_queue_rescan_work(mtk_dev->pdev);
	} else {
		MTK_DBG(mtk_dev->pdev, TAG, "HotPlug Enabled,Not Re-Scan after RGU IRQ arrived\n");
	}
}

static int rgu_handler_func(void *data)
{
	struct mtk_pci_dev *mtk_dev;
	struct ccci_modem *modem;

	mtk_dev = (struct mtk_pci_dev *)data;
	if (unlikely(!mtk_dev)) {
		MTK_PR_ERR(TAG, "Invalid arguments!\n");
		return -EINVAL;
	}

	modem = (struct ccci_modem *)mtk_dev->ccci_md;

	MTK_NOTICE(mtk_dev->pdev, TAG, "device RGU IRQ arrived\n");
	mtk_clear_rgu_irq(mtk_dev);

	if (atomic_read(&mtk_dev->rgu_pci_irq_en) == 0) {
		atomic_set(&modem->rgu_irq_assered_in_suspend, 1);
		goto exit;
	}

	atomic_set(&modem->rgu_irq_assered, 1);
	mtk_pcie_set_ext_int_mask(mtk_dev, SAP_RGU_INT, true);
	queue_delayed_work(modem->rgu_workqueue, &modem->rgu_irq_work,
			   msecs_to_jiffies(0));

exit:
	return IRQ_HANDLED;
}

static void mtk_pcie_register_rgu_isr(void *param)
{
	struct mtk_pci_dev *mtk_dev;
	struct ccci_modem *modem;

	mtk_dev = (struct mtk_pci_dev *)param;
	modem = (struct ccci_modem *)mtk_dev->ccci_md;

	modem->rgu_workqueue = create_singlethread_workqueue("rgu_workqueue");
	INIT_DELAYED_WORK(&modem->rgu_irq_work, rgu_irq_work_fn);

	/* registers RGU callback isr with PCIE driver */
	mtk_pcie_set_ext_int_mask(mtk_dev, SAP_RGU_INT, true);
	mtk_pcie_clr_ext_int_sts(mtk_dev, SAP_RGU_INT);
	mtk_pcie_register_ext_int_callback(mtk_dev, SAP_RGU_INT,
					   rgu_handler_func, (void *)mtk_dev);
	mtk_pcie_set_ext_int_mask(mtk_dev, SAP_RGU_INT, false);
}

static void md_exception(struct ccci_modem *md, enum hif_ex_stage stage)
{
	int ex_hif_id;

	ex_hif_id = GET_HIF_ID(md->index, HIF_PATH_EX);
	MTK_INFO(md->mtk_dev->pdev, TAG, "EX CCIF HS state:%d\n", stage);
	switch (stage) {
	case HIF_EX_INIT:
		ccci_hif_exception(md->index, HIF_FLAG_CTRL_DATA, HIF_EX_INIT);
		ccci_hif_ex_handshake(md->index, ex_hif_id, HIF_EX_INIT);
		break;
	case HIF_EX_INIT_DONE:
		ccci_hif_exception(md->index,
				   HIF_FLAG_CTRL_DATA, HIF_EX_INIT_DONE);
		ccci_hif_ex_handshake(md->index, ex_hif_id, HIF_EX_INIT_DONE);
		break;
	case HIF_EX_CLEARQ_DONE:
		/* give DHL some time to flush data */
		msleep(2000);
		port_reset(md->index);
		ccci_hif_exception(md->index,
				   HIF_FLAG_CTRL_DATA, HIF_EX_CLEARQ_DONE);
		ccci_hif_ex_handshake(md->index, ex_hif_id, HIF_EX_CLEARQ_DONE);
		break;
	case HIF_EX_ALLQ_RESET:
		md->per_md_data.is_in_ee_dump = 1;
		ccci_hif_exception(md->index,
				   HIF_FLAG_CTRL_DATA, HIF_EX_ALLQ_RESET);
		ccci_hif_ex_handshake(md->index, ex_hif_id, HIF_EX_ALLQ_RESET);
		break;
	default:
		break;
	};
}

static int wait_hif_ex_hk_event(struct ccci_modem *md, int event_id)
{
	int cnt = 500; /* MD timeout is 10s */
	int time_once = 10;
	struct md_sys1_info *md_info = (struct md_sys1_info *)md->private_data;

	while (cnt > 0) {
		if (md_info->exp_id & (1 << event_id)) {
			MTK_INFO(md->mtk_dev->pdev, TAG, "EX CCIF HS poll RCHNUM 0x%-4X\n",
				 md_info->exp_id);
			return 0;
		}
		msleep(time_once);
		cnt--;
	}
	return -1;
}

static int md_ee_handshake(struct ccci_modem *md, int timeout)
{
	struct mtk_pci_dev *mtk_dev = (struct mtk_pci_dev *)md->mtk_dev;
	int ret;

	MTK_NOTICE(mtk_dev->pdev, TAG, "EX CCIF HS start\n");
	md_exception(md, HIF_EX_INIT);
	ret = wait_hif_ex_hk_event(md, EXP_ID_EXCEPTION_INIT_DONE);
	if (ret == -1) {
		MTK_ERR(mtk_dev->pdev, TAG, "EX CCIF HS timeout, RCHNUM %d\n",
			EXP_ID_EXCEPTION_INIT_DONE);
	}

	md_exception(md, HIF_EX_INIT_DONE);

	ret = wait_hif_ex_hk_event(md, EXP_ID_EXCEPTION_CLEARQ_DONE);
	if (ret == -1) {
		MTK_ERR(mtk_dev->pdev, TAG, "EX CCIF HS timeout, RCHNUM %d\n",
			EXP_ID_EXCEPTION_CLEARQ_DONE);
	}

	md_exception(md, HIF_EX_CLEARQ_DONE);

	ret = wait_hif_ex_hk_event(md, EXP_ID_EXCEPTION_ALLQ_RESET);
	if (ret == -1) {
		MTK_ERR(mtk_dev->pdev, TAG, "EX CCIF HS timeout, RCHNUM %d\n",
			EXP_ID_EXCEPTION_ALLQ_RESET);
	}

	md_exception(md, HIF_EX_ALLQ_RESET);

	MTK_NOTICE(mtk_dev->pdev, TAG, "EX CCIF HS DONE\n");
	return 0;
}

static inline int md_sys1_sw_init(struct ccci_modem *md)
{
	int ret;
	struct mtk_pci_dev *mtk_dev;

	mtk_dev = md->mtk_dev;
	mutex_init(&ctl_cfg_mutex);

	/* register the mhccif isr for md exception (bit 1~4),
	 * port enum notification (bit 5)
	 * async handshake notification(bit 15, 16)
	 */
	md_mhccif_mask_set(md, 0x1803E, 1);
	ret = mtk_pcie_register_mhccif_ext_int_callback(mtk_dev, CLDMA1_INT,
							0x1803E, pcie_mhccif_isr, md);
	if (ret != 0)
		MTK_ERR(mtk_dev->pdev, TAG, "failed to register the mhccif isr!\n");
	else
		md_mhccif_mask_set(md, 1 << PORT_ENUM_SIGNAL, 0);

	/* register rgu irq handler for sAP exception notification */
	atomic_set(&mtk_dev->rgu_pci_irq_en, 1);
	mtk_pcie_register_rgu_isr((void *)mtk_dev);
	return ret;
}

struct feature_query {
	u32 head_pattern;
	struct ccci_feature_support feature_set[FEATURE_COUNT];
	u32 tail_pattern;
};

static void prepare_host_rt_data_requry(struct core_sys_info *core)
{
	struct ccci_header *ccci_h;
	struct sk_buff *skb = NULL;
	struct ctrl_msg_header *ctrl_msg_h = NULL;
	struct feature_query *ft_query = NULL;
	int packet_size;

	packet_size = sizeof(struct ccci_header)
				  + sizeof(struct ctrl_msg_header)
				  + sizeof(struct feature_query);
	skb = ccci_alloc_skb(packet_size, 0, 1);
	if (!skb) {
		MTK_PR_ERR(TAG, "core%d, can't send hs1 message\n", core->index);
		return;
	}
	skb_put(skb, packet_size);
	/* fill ccci header */
	ccci_h = (struct ccci_header *)skb->data;
	ccci_h->data[0] = 0;
	ccci_h->data[1] = packet_size;
	ccci_h->channel = core->ctl_port->tx_ch;
	ccci_h->seq_num = 0;
	ccci_h->reserved = 0;
	/* fill control message */
	ctrl_msg_h = (struct ctrl_msg_header *)(skb->data +
						sizeof(struct ccci_header));
	ctrl_msg_h->ctrl_msg_id = CTL_ID_HS1_MSG;
	ctrl_msg_h->reserved = 0;
	ctrl_msg_h->data_length = sizeof(struct feature_query);
	/* fill feature query */
	ft_query = (struct feature_query *)(skb->data +
					    sizeof(struct ccci_header) +
					    sizeof(struct ctrl_msg_header));
	ft_query->head_pattern = MD_FEATURE_QUERY_PATTERN;
	memcpy(ft_query->feature_set, core->feature_set,
	       sizeof(struct ccci_feature_support) * FEATURE_COUNT);
	ft_query->tail_pattern = MD_FEATURE_QUERY_PATTERN;
	/* send HS1 msg to device */
	dump_runtime_rawdata(skb->data, skb->len);
	ccci_port_send_hif(core->ctl_port, skb, 0, 1);
}

static int prepare_device_rt_data(struct core_sys_info *core, void *data,
				  int data_length)
{
	struct feature_query *md_feature;
	struct sk_buff *skb = NULL;
	struct ccci_runtime_feature rt_feature;
	struct ccci_header *ccci_h;
	struct ctrl_msg_header *ctrl_msg_h;
	int packet_size = 0;
	int i;
	char *rt_data = NULL;

	skb = ccci_alloc_skb(SKB_4K, 0, 1);
	if (!skb) {
		MTK_PR_ERR(TAG, "core%d, can't send hs1 message\n", core->index);
		return -1;
	}
	/* fill ccci header */
	ccci_h = (struct ccci_header *)skb->data;
	ccci_h->data[0] = 0;
	ccci_h->channel = core->ctl_port->tx_ch;
	ccci_h->seq_num = 0;
	ccci_h->reserved = 0;
	/* fill control message header */
	ctrl_msg_h = (struct ctrl_msg_header *)
				 (skb->data + sizeof(struct ccci_header));
	ctrl_msg_h->ctrl_msg_id = CTL_ID_HS3_MSG;
	ctrl_msg_h->reserved = 0;
	rt_data = (skb->data + sizeof(struct ccci_header) +
		   sizeof(struct ctrl_msg_header));

	/* parse md runtime data requry */
	md_feature = (struct feature_query *)data;
	if (md_feature->head_pattern != MD_FEATURE_QUERY_PATTERN ||
	    md_feature->tail_pattern != MD_FEATURE_QUERY_PATTERN) {
		MTK_PR_ERR(TAG, "md_feature pattern is wrong: head 0x%x, tail 0x%x\n",
			   md_feature->head_pattern, md_feature->tail_pattern);
		return -1;
	}
	/* fill runtime feature */
	for (i = 0; i < FEATURE_COUNT; i++) {
		memset(&rt_feature, 0, sizeof(struct ccci_runtime_feature));
		rt_feature.feature_id = i;
		if (md_feature->feature_set[i].support_mask ==
			CCCI_FEATURE_NOT_EXIST) {
			rt_feature.support_info = md_feature->feature_set[i];
		} else if (md_feature->feature_set[i].support_mask ==
			CCCI_FEATURE_MUST_SUPPORT) {
			rt_feature.support_info = md_feature->feature_set[i];
		} else if (md_feature->feature_set[i].support_mask ==
			CCCI_FEATURE_OPTIONAL_SUPPORT) {
			if (md_feature->feature_set[i].version ==
				core->support_feature_set[i].version &&
				core->support_feature_set[i].support_mask >=
				CCCI_FEATURE_MUST_SUPPORT) {
				rt_feature.support_info.support_mask =
					CCCI_FEATURE_MUST_SUPPORT;
				rt_feature.support_info.version =
					core->support_feature_set[i].version;
			} else {
				rt_feature.support_info.support_mask =
					CCCI_FEATURE_NOT_SUPPORT;
				rt_feature.support_info.version =
					core->support_feature_set[i].version;
			}
		} else if (md_feature->feature_set[i].support_mask ==
			CCCI_FEATURE_SUPPORT_BACKWARD_COMPAT) {
			if (md_feature->feature_set[i].version >=
				core->support_feature_set[i].version) {
				rt_feature.support_info.support_mask =
					CCCI_FEATURE_MUST_SUPPORT;
				rt_feature.support_info.version =
					core->support_feature_set[i].version;
			} else {
				rt_feature.support_info.support_mask =
					CCCI_FEATURE_NOT_SUPPORT;
				rt_feature.support_info.version =
					core->support_feature_set[i].version;
			}
		}
		if (rt_feature.support_info.support_mask ==
			CCCI_FEATURE_MUST_SUPPORT) {
			switch (rt_feature.feature_id) {
			default:
				break;
			};
		} else {
			rt_feature.data_len = 0;
			append_runtime_feature(&rt_data, &rt_feature, NULL);
		}
		packet_size += (sizeof(struct ccci_runtime_feature) + rt_feature.data_len);
	}
	ctrl_msg_h->data_length = packet_size;
	ccci_h->data[1] = packet_size + sizeof(struct ctrl_msg_header) +
			  sizeof(struct ccci_header);
	skb_put(skb, ccci_h->data[1]);
	/* send HS3 msg to device */
	dump_runtime_rawdata(skb->data, skb->len);
	ccci_port_send_hif(core->ctl_port, skb, 0, 1);
	return 0;
}

static int parse_host_rt_data(struct core_sys_info *core,
			      void *data, int data_length)
{
	struct ccci_runtime_feature *rt_feature;
	unsigned char *rt_ft_data, *ft_data;
	int ft_id_index, offset;
	unsigned char ft_spt_st, ft_spt_cfg, cur_ft_spt = 0;
	int ret = 0;

	offset = sizeof(struct feature_query);
	for (ft_id_index = 0;
		 ft_id_index < FEATURE_COUNT && offset < data_length;
		 ft_id_index++) {
		rt_ft_data = data + offset;
		rt_feature = (struct ccci_runtime_feature *)rt_ft_data;
		ft_spt_st = rt_feature->support_info.support_mask;
		ft_spt_cfg = core->feature_set[ft_id_index].support_mask;
		ft_data = rt_feature->data;
		MTK_PR_DBG(TAG, "runtime feature%d (%d,%d)\n",
			   ft_id_index, ft_spt_cfg, ft_spt_st);
		if (ft_spt_cfg == CCCI_FEATURE_NOT_EXIST ||
		    ft_spt_cfg == CCCI_FEATURE_NOT_SUPPORT) {
			offset += sizeof(struct ccci_runtime_feature)
				+ rt_feature->data_len;
			continue;
		}
		if (ft_spt_cfg == CCCI_FEATURE_MUST_SUPPORT) {
			if (ft_spt_st != CCCI_FEATURE_MUST_SUPPORT) {
				MTK_PR_ERR(TAG, "dismatch: runtime feature%d (%d,%d)\n",
					   ft_id_index, ft_spt_cfg, ft_spt_st);
				ret = -1;
				break;
			}
			cur_ft_spt = CCCI_FEATURE_MUST_SUPPORT;
		} else if (ft_spt_cfg == CCCI_FEATURE_OPTIONAL_SUPPORT) {
			cur_ft_spt = ft_spt_cfg;
		} else if (ft_spt_cfg == CCCI_FEATURE_SUPPORT_BACKWARD_COMPAT) {
			if (ft_spt_st == CCCI_FEATURE_MUST_SUPPORT) {
				cur_ft_spt = CCCI_FEATURE_MUST_SUPPORT;
			} else {
				MTK_PR_ERR(TAG, "dismatch: runtime feature%d (%d,%d)\n",
					   ft_id_index, ft_spt_cfg, ft_spt_st);
				ret = -1;
				break;
			}
		}

		if (cur_ft_spt == CCCI_FEATURE_MUST_SUPPORT) {
			switch (ft_id_index) {
			case RT_ID_MD_PORT_ENUM:
			case RT_ID_SAP_PORT_ENUM:
				ccci_port_node_control(core->ctl_port->md_id, ft_data);
				break;
			default:
				break;
			}
		}
		offset += sizeof(struct ccci_runtime_feature) + rt_feature->data_len;
	}
	return ret;
}

static struct core_ops ops_dec[CORE_ID_MAX] = {
	[CORE_ID_MD] = {
		.prepare_requry = &prepare_host_rt_data_requry,
		.parse_host_rtdata = &parse_host_rt_data,
		.prepare_rt_data = &prepare_device_rt_data,
	},
	[CORE_ID_SAP] = {
		.prepare_requry = &prepare_host_rt_data_requry,
		.parse_host_rtdata = &parse_host_rt_data,
		.prepare_rt_data = &prepare_device_rt_data,
	},
};

static void core_reset(struct core_sys_info *core_info)
{
	struct ccci_fsm_ctl *fsm_ctl = NULL;

	atomic_set(&core_info->ready, 0);
	fsm_ctl = fsm_get_entity_by_md_id(0);

	if (!fsm_ctl) {
		MTK_PR_ERR(TAG, "fsm ctrl isn't initialized/n");
		return;
	}
	/* Append HS2 EXIT event to exit the work "core_hk_handler" if the last
	 * handshake wasn't done yet.
	 * Remember to clear this event before entering the work "core_hk_handler".
	 */
	switch (core_info->index) {
	case CORE_ID_MD:
		fsm_append_event(fsm_ctl, CCCI_EVENT_MD_HS2_EXIT, NULL, 0);
		break;
	case CORE_ID_SAP:
		fsm_append_event(fsm_ctl, CCCI_EVENT_AP_HS2_EXIT, NULL, 0);
		break;
	default:
		break;
	}
}

static int core_init(struct core_sys_info *core_info,
		     const char *name, void (*func)(struct work_struct *work))
{
	atomic_set(&core_info->ready, 0);
	core_info->worker =
		alloc_workqueue("%s", WQ_UNBOUND | WQ_MEM_RECLAIM | WQ_HIGHPRI, 0, name);
	INIT_WORK(&core_info->core_work, func);
	switch (core_info->index) {
	case CORE_ID_MD:
		core_info->feature_set[RT_ID_MD_PORT_ENUM].support_mask =
			CCCI_FEATURE_MUST_SUPPORT;
		core_info->ops = &ops_dec[CORE_ID_MD];
		break;
	case CORE_ID_SAP:
		core_info->feature_set[RT_ID_SAP_PORT_ENUM].support_mask =
			CCCI_FEATURE_MUST_SUPPORT;
		core_info->ops = &ops_dec[CORE_ID_SAP];
		break;
	default:
		break;
	}
	return 0;
}

static void core_hk_handler(struct core_sys_info *core_info,
			    struct ccci_fsm_ctl *ctl, enum ccci_fsm_event_state event_id,
			    enum ccci_fsm_event_state err_detect)
{
	struct ccci_fsm_event *event;
	unsigned long flags;
	int ret = 0;

	core_info->ops->prepare_requry(core_info);
	MTK_PR_NOTICE(TAG, "core%d handshake 1 done", core_info->index);
	while (1) {
		spin_lock_irqsave(&ctl->event_lock, flags);
		if (!list_empty(&ctl->event_queue)) {
			event = list_first_entry(&ctl->event_queue,
						 struct ccci_fsm_event, entry);
			if (event->event_id == err_detect) {
				list_del(&event->entry);
				MTK_PR_ERR(TAG, "core:%d handshake 2 exit\n", core_info->index);
				spin_unlock_irqrestore(&ctl->event_lock, flags);
				kfree(event);
				return;
			}
			if (event->event_id == event_id) {
				list_del(&event->entry);
				spin_unlock_irqrestore(&ctl->event_lock, flags);
				if (atomic_read(&ctl->exp_flg))
					return;
				ret = core_info->ops->parse_host_rtdata(core_info,
									event->data,
									event->length);
				if (ret == 0) {
					MTK_PR_NOTICE(TAG, "core:%d handshake 2 done:%d\n",
						      core_info->index, ret);
					if (atomic_read(&ctl->exp_flg))
						return;
					ret = core_info->ops->prepare_rt_data(core_info,
									      event->data,
									      event->length);
				} else {
					MTK_PR_ERR(TAG, "core:%d handshake 2 fail:%d\n",
						   core_info->index, ret);
				}
				if (ret == 0) {
					MTK_PR_NOTICE(TAG, "core:%d handshake 3 done",
						      core_info->index);
					atomic_set(&core_info->ready, 1);
					wake_up(&ctl->async_hk_wq);
				} else {
					MTK_PR_ERR(TAG, "core:%d handshake 3 fail:%d",
						   core_info->index, ret);
				}
				MTK_PR_INFO(TAG, "event %d is completed", event->event_id);
				kfree(event);
				break;
			}
			spin_unlock_irqrestore(&ctl->event_lock, flags);
		} else {
			spin_unlock_irqrestore(&ctl->event_lock, flags);
			wait_event_interruptible(ctl->event_wq,
						 !list_empty(&ctl->event_queue));
		}
	}
}

static void md_hk_wq(struct work_struct *work)
{
	struct core_sys_info *core_info = container_of(work,
			struct core_sys_info, core_work);
	struct ccci_modem *md = container_of(core_info,
			struct ccci_modem, core_md);
	struct ccci_fsm_ctl *ctl = fsm_get_entity_by_md_id(md->index);

	if (unlikely(!ctl)) {
		MTK_PR_ERR(TAG, "Invalid Arguments. ccci_fsm_ctl is null");
		return;
	}

	/* Clear the HS2 EXIT event appended in core_reset(). */
	fsm_clear_event(ctl, CCCI_EVENT_MD_HS2_EXIT);
	ccci_switch_hif_cfg(md->index, HIF_PATH_CTRL, HIF_CFG1);
	ccci_hif_start(md->index, HIF_FLAG_CTRL);
	fsm_broadcast_state(ctl, BOOT_WAITING_FOR_HS2);
	core_hk_handler(core_info, ctl, CCCI_EVENT_MD_HS2, CCCI_EVENT_MD_HS2_EXIT);
}

static void sap_hk_wq(struct work_struct *work)
{
	struct core_sys_info *core_info = container_of(work,
			struct core_sys_info, core_work);
	struct ccci_modem *md = container_of(core_info,
			struct ccci_modem, core_sap);
	struct ccci_fsm_ctl *ctl = fsm_get_entity_by_md_id(md->index);

	if (unlikely(!ctl)) {
		MTK_PR_ERR(TAG, "Invalid Arguments. ccci_fsm_ctl is null");
		return;
	}
	/* Clear the HS2 EXIT event appended in core_reset(). */
	fsm_clear_event(ctl, CCCI_EVENT_AP_HS2_EXIT);
	ccci_hif_stop(md->index, HIF_FLAG_CTRL_1);
	ccci_switch_hif_cfg(md->index, HIF_PATH_CTRL_1, HIF_CFG_DEF);
	ccci_hif_start(md->index, HIF_FLAG_CTRL_1);
	core_hk_handler(core_info, ctl, CCCI_EVENT_SAP_HS2, CCCI_EVENT_AP_HS2_EXIT);
}

static int md_init(struct ccci_modem *md)
{
	md->core_md.index = CORE_ID_MD;
	md->core_sap.index = CORE_ID_SAP;
	core_init(&md->core_md, "md_hk_wq", md_hk_wq);
	core_init(&md->core_sap, "sap_hk_wq", sap_hk_wq);
	return 0;
}

static int md_uninit(struct ccci_modem *md)
{
	destroy_workqueue(md->core_sap.worker);
	destroy_workqueue(md->core_md.worker);
	destroy_workqueue(md->rgu_workqueue);
	return 0;
}

static int md_start(struct ccci_modem *md)
{
	atomic_set(&md->reset_on_going, 0);
	md->per_md_data.md_dbg_dump_flag = MD_DBG_DUMP_AP_REG;
	ex_enable_irq(md);
	md_power_on(md);
	/* start CTRL/Data path HIF */
	ccci_hif_start(md->index, HIF_FLAG_DATA);

	return 0;
}

static int md_dump_info(struct ccci_modem *md,
			enum modem_dump_flag flag, void *buff, int length)
{
	if (flag & DUMP_FLAG_CTRL_HIF) {
		MTK_DBG(md->mtk_dev->pdev, TAG, "Dump AP CTRL HIF REG\n");
		ccci_hif_dump_status(md->index,
				     HIF_FLAG_CTRL, DUMP_FLAG_HIF, NULL, 0);
	}

	if (flag & DUMP_FLAG_DATA_HIF) {
		MTK_DBG(md->mtk_dev->pdev, TAG, "Dump AP DATA HIF REG\n");
		ccci_hif_dump_status(md->index,
				     HIF_FLAG_DATA, DUMP_FLAG_HIF, NULL, 0);
	}

	if (flag & DUMP_FLAG_CTRL_IRQ_STATUS) {
		MTK_DBG(md->mtk_dev->pdev, TAG, "Dump AP CTRL IRQ status\n");
		ccci_hif_dump_status(md->index,
				     HIF_FLAG_CTRL, DUMP_FLAG_IRQ_STATUS, NULL, 0);
	}

	if (flag & DUMP_FLAG_DATA_IRQ_STATUS) {
		MTK_DBG(md->mtk_dev->pdev, TAG, "Dump AP DATA IRQ status\n");
		ccci_hif_dump_status(md->index,
				     HIF_FLAG_DATA, DUMP_FLAG_IRQ_STATUS, NULL, 0);
	}

	return length;
}

static int md_evt_notify_hd(struct ccci_modem *md, enum md_event_id evt_id)
{
	struct ccci_fsm_ctl *ctl = fsm_get_entity_by_md_id(md->index);
	struct md_sys1_info *md_info = (struct md_sys1_info *)md->private_data;
	unsigned int hif_id = GET_HIF_ID(md->index, HIF_PATH_EX);//EX HIF
	unsigned long flags;
	unsigned int int_sta;
	void __iomem *mhccif_base;

	switch (evt_id) {
	case FSM_PRE_START:
		md_mhccif_mask_set(md, 1 << PORT_ENUM_SIGNAL, 0);
		break;
	case FSM_START:
		md_mhccif_mask_set(md, 1 << PORT_ENUM_SIGNAL, 1);
		spin_lock_irqsave(&md_info->exp_spinlock, flags);
		int_sta = ccci_hif_get_event_id(md->index, hif_id);
		md_info->exp_id |= int_sta;
		MTK_PR_INFO_RL(TAG, "mhccif = 0x%x, exp_id = 0x%x\n",
			       int_sta, md_info->exp_id);
		if (md_info->exp_id & (1 << EXP_ID_EXCEPTION_INIT)) {
			atomic_set(&ctl->exp_flg, 1);
			md_info->exp_id &= ~(1 << EXP_ID_EXCEPTION_INIT);
			md_info->exp_id &= ~(1 << ASYNC_MD_HK_SIGNAL);
			md_info->exp_id &= ~(1 << ASYNC_SAP_HK_SIGNAL);
		} else {
			/* start handshake if MD not assert */
			if (md_info->exp_id & (1 << ASYNC_SAP_HK_SIGNAL)) {
				queue_work(md->core_sap.worker, &md->core_sap.core_work);
				md_info->exp_id &= ~(1 << ASYNC_SAP_HK_SIGNAL);
				mhccif_base = md->mtk_dev->base_addr.mhccif_rc_base;
				iowrite32(1 << ASYNC_SAP_HK_SIGNAL,
					  REG_EP2RC_SW_INT_ACK(mhccif_base));
				md_mhccif_mask_set(md, 1 << ASYNC_SAP_HK_SIGNAL, 1);
			} else {
				/* unmask async handshake interrupt */
				md_mhccif_mask_set(md, 1 << ASYNC_SAP_HK_SIGNAL, 0);
			}

			if (md_info->exp_id & (1 << ASYNC_MD_HK_SIGNAL)) {
				queue_work(md->core_md.worker, &md->core_md.core_work);
				md_info->exp_id &= ~(1 << ASYNC_MD_HK_SIGNAL);
				mhccif_base = md->mtk_dev->base_addr.mhccif_rc_base;
				iowrite32(1 << ASYNC_MD_HK_SIGNAL,
					  REG_EP2RC_SW_INT_ACK(mhccif_base));
				md_mhccif_mask_set(md, 1 << ASYNC_MD_HK_SIGNAL, 1);
			} else {
				/* unmask async handshake interrupt */
				md_mhccif_mask_set(md, 1 << ASYNC_MD_HK_SIGNAL, 0);
			}
		}

		spin_unlock_irqrestore(&md_info->exp_spinlock, flags);
		/* unmask exception interrupt */
		md_mhccif_mask_set(md,
				   1 << EXP_ID_EXCEPTION_INIT |
				   1 << EXP_ID_EXCEPTION_INIT_DONE |
				   1 << EXP_ID_EXCEPTION_CLEARQ_DONE |
				   1 << EXP_ID_EXCEPTION_ALLQ_RESET, 0);
		break;
	case FSM_READY:
		/* mask async handshake interrupt */
		md_mhccif_mask_set(md,
				   1 << ASYNC_SAP_HK_SIGNAL |
				   1 << ASYNC_MD_HK_SIGNAL, 1);
		break;
	}
	return 0;
}

static struct ccci_modem_ops md_ops = {
	.init = &md_init,
	.uninit = &md_uninit,
	.start = &md_start,
	.ee_handshake = &md_ee_handshake,
	.dump_info = &md_dump_info,
	.md_event_notify = &md_evt_notify_hd,
};

static ssize_t md_dump_show(struct ccci_modem *md, char *buf)
{
	int count;

	count = snprintf(buf, 256,
			 "support: ccif cldma register smem image layout\n");
	return count;
}

static ssize_t md_dump_store(struct ccci_modem *md,
			     const char *buf, size_t count)
{
	int qno = 0; /* default qno is 0 */

	mtk_pcie_msix_status_get(IREG_BASE(md->mtk_dev));
	if (strncmp(buf, "ctrlpath", 8) == 0) {
		if (count - 1 > strlen("ctrlpath")) {
			/* one space between "ctrlpath" and "qno" */
			qno = buf[strlen("ctrlpath") + 1] - '0';
			if (qno > 7 || qno < 0)
				qno = -1;

			MTK_PR_DBG(TAG, "dump ctrl path: qno = %d\n", qno);
		}
		ccci_hif_dump_status(md->index,
				     HIF_FLAG_CTRL | HIF_FLAG_CTRL_1,
				     DUMP_FLAG_HIF, NULL, qno);
		}

	if (strncmp(buf, "datapath", count - 1) == 0) {
		ccci_hif_dump_status(md->index,
				     HIF_FLAG_DATA, DUMP_FLAG_CLDMA, NULL, -1);
	}
	if (strncmp(buf, "mhccif", count - 1) == 0) {
		MTK_PR_NOTICE(TAG, "control exp_id: %x, dummy_register: %x\n",
			      ccci_hif_get_event_id(md->index, HIF_ID_PCIE),
			      ccci_dummy_register_val_get(md, 0));
	}
	return count;
}

static ssize_t md_parameter_show(struct ccci_modem *md, char *buf)
{
	int count;

	count = snprintf(buf, 20, "modem parameter:\n");
	count += snprintf(buf + count, 20, "brom_dl_flag=%d\n", brom_dl_flag);

	return count;
}

static ssize_t md_parameter_store(struct ccci_modem *md,
				  const char *buf, size_t count)
{
	char id = *buf - '0';

	switch (id) {
	case 1:
		MTK_INFO(md->mtk_dev->pdev, TAG, "set brom dl flag\n");
		brom_dl_flag = 1;
		break;
	case 2:
		MTK_INFO(md->mtk_dev->pdev, TAG, "clear brom dl flag\n");
		brom_dl_flag = 0;
		break;
	default:
		break;
	}
	return count;
}

CCCI_MD_ATTR(NULL, dump, 0660, md_dump_show, md_dump_store);
CCCI_MD_ATTR(NULL, parameter, 0660, md_parameter_show, md_parameter_store);

static void md_sysfs_init(struct ccci_modem *md)
{
	struct mtk_pci_dev *mtk_dev = (struct mtk_pci_dev *)md->mtk_dev;
	int ret;

	ccci_md_attr_dump.modem = md;
	ret = sysfs_create_file(&md->kobj, &ccci_md_attr_dump.attr);
	if (ret)
		MTK_ERR(mtk_dev->pdev, TAG, "fail to add sysfs node %s %d\n",
			ccci_md_attr_dump.attr.name, ret);

	ccci_md_attr_parameter.modem = md;
	ret = sysfs_create_file(&md->kobj, &ccci_md_attr_parameter.attr);
	if (ret)
		MTK_ERR(mtk_dev->pdev, TAG, "fail to add sysfs node %s %d\n",
			ccci_md_attr_parameter.attr.name, ret);
}

static struct syscore_ops md_cldma_sysops = {
	.suspend = ccci_modem_syssuspend,
	.resume = ccci_modem_sysresume,
};

static inline void start_device(unsigned char md_id)
{
	u32 dummy_register;

	struct ccci_fsm_ctl *fsm_ctl = fsm_get_entity_by_md_id(md_id);
	struct ccci_modem *md = ccci_md_get_modem_by_id(md_id);

	if (!fsm_ctl) {
		MTK_PR_ERR(TAG, "fsm ctrl isn't initialized/n");
		return;
	}

	/* read PCIe Dummy Register */
	dummy_register = ccci_dummy_register_val_get(md, 0);

	if (dummy_register == 0xffffffff) {
		MTK_PR_ERR(TAG, "failed to read PCIe register/n");
		mtk_pci_read_pcistate_regs(md->mtk_dev);
		return;
	}

	ccci_port_init(md_id, PORT_CFG1);

	if (fsm_ctl)
		fsm_append_command(fsm_ctl, CCCI_COMMAND_PRE_START, 0);
}

static void ccci_md_structure_reset(struct ccci_modem *md)
{
	struct md_sys1_info *md_info;

	md->ops = &md_ops;
	/* initial modem private data */
	md_info = (struct md_sys1_info *)md->private_data;
	md_info->exp_id = 0;
	spin_lock_init(&md_info->exp_spinlock);
	atomic_set(&md_info->md_ex_irq_enabled, 1);
	atomic_set(&md->reset_on_going, 1);
	/* IRQ is default enabled after request_irq */
	atomic_set(&md->wdt_enabled, 1);
}

static void ccci_md_structure_init(struct ccci_modem *md, struct ccci_dev_cfg *dev_cfg)
{
	md->index = dev_cfg->index;
	md->per_md_data.md_capability = dev_cfg->capability;
	ccci_md_structure_reset(md);
}

static int ccci_pci_event_callback(u32 event, void *data)
{
	int ret = 0;
	struct mtk_pci_dev *mtk_dev = data;
	struct ccci_modem *md;
	struct ccci_fsm_ctl *fsm_ctl;

	if (unlikely(!data)) {
		MTK_PR_ERR(TAG, "Invalid Arguments\n");
		return -EINVAL;
	}

	md = mtk_dev->ccci_md;
	fsm_ctl = fsm_get_entity_by_md_id(md->index);

	switch (event) {
	case PCIE_EVENT_L3ENTER:
		MTK_INFO(mtk_dev->pdev, TAG, "PCI L3ENTER EVENT\n");
		ret = fsm_append_command(fsm_ctl, CCCI_COMMAND_STOP, 1);
		break;
	case PCIE_EVENT_L3EXIT:
		MTK_INFO(mtk_dev->pdev, TAG, "PCI L3EXIT EVENT\n");
		mtk_pcie_set_ext_int_mask(mtk_dev, SAP_RGU_INT, true);
		mtk_pcie_clr_ext_int_sts(mtk_dev, SAP_RGU_INT);
		atomic_set(&mtk_dev->rgu_pci_irq_en, 1);
		mtk_pcie_set_ext_int_mask(mtk_dev, SAP_RGU_INT, false);
		ret = fsm_append_command(fsm_ctl, CCCI_COMMAND_PRE_START, 0);
		break;
	default:
		MTK_INFO(mtk_dev->pdev, TAG, "Unknown PCI event\n");
		break;
	}
	return ret;
}

int ccci_modem_reset(struct mtk_pci_dev *mtk_dev)
{
	struct ccci_modem *md;

	if (unlikely(!mtk_dev)) {
		MTK_PR_ERR(TAG, "Invalid arguments");
		return -EINVAL;
	}
	md = mtk_dev->ccci_md;
	ccci_md_reset(md);

	ccci_md_structure_reset(md);

	md->mtk_dev = mtk_dev;
	ccci_md_register_reset(md);
	ccci_hif_reset(md->index, HIF_FLAG_CTRL_DATA, 0);//reset hif queue
	port_reset(md->index);

	/* hook up to device */
	mtk_dev->ccci_md = md;
	md->md_init_finish = 1;

	MTK_INFO(mtk_dev->pdev, TAG, "ccci modem reset done\n");

	core_reset(&md->core_md);
	core_reset(&md->core_sap);
	return 0;
}

int ccci_modem_init(struct mtk_pci_dev *mtk_dev)
{
	struct ccci_modem *md;
	int md_id;
	struct ccci_dev_cfg dev_cfg;
	int err;

	/* allocate and initialize md ctrl memory */
	md = ccci_md_alloc(sizeof(struct md_sys1_info));
	if (!md) {
		MTK_ERR(mtk_dev->pdev, TAG,
			"failed to alloc memory for modem ctrl structure\n");
		return -1;
	}

	err = md_get_mdsys1_hw_info(mtk_dev, &dev_cfg, md);
	if (err) {
		MTK_ERR(mtk_dev->pdev, TAG, "failed to get hw info, err:%d\n", err);
		kfree(md->private_data);
		kfree(md);
		return -1;
	}

	/* initialize md ctrl block */
	ccci_md_structure_init(md, &dev_cfg);
	ccci_md_register(md);

	md_id = dev_cfg.index;

	/* init the data path */
	ccmni_init(md_id, mtk_dev);

	/* init HIF */
	ccci_hif_init(md_id, HIF_FLAG_CTRL_DATA);
	ccci_hif_init(md_id, HIF_FLAG_EX);
	/* register SYS CORE suspend resume call back */
	register_syscore_ops(&md_cldma_sysops);
	/* add sysfs entries */
	md_sysfs_init(md);
	/* hook up to device */
	md->mtk_dev = mtk_dev;
	mtk_dev->ccci_md = md;
	start_device(md_id);
	md_sys1_sw_init(md);
	/* register event callback to PCIE */
	mtk_pcie_register_event_callback(mtk_dev,
					 ccci_pci_event_callback, (void *)mtk_dev);

	md->md_init_finish = 1;
	return 0;
}

int ccci_modem_exit(struct mtk_pci_dev *mtk_dev)
{
	struct ccci_fsm_ctl *fsm_ctl;
	struct ccci_modem *md = (struct ccci_modem *)(mtk_dev->ccci_md);

	if (!md)
		return 0;

	if (md->md_init_finish) {
		fsm_ctl = fsm_get_entity_by_md_id(md->index);
		/* change fsm state, stopping will auto jump to stopped */
		fsm_append_command(fsm_ctl, CCCI_COMMAND_PRE_STOP, 1);

		/* remove the data path */
		ccmni_exit(md->index, mtk_dev);

		MTK_INFO(mtk_dev->pdev, TAG, "ccci modem unregister\n");
		ccci_md_unregister(md);

		unregister_syscore_ops(&md_cldma_sysops);
		MTK_INFO(mtk_dev->pdev, TAG, "ccci hif exit\n");
		ccci_hif_uninit(md->index, HIF_FLAG_CTRL_DATA);
		ccci_hif_uninit(md->index, HIF_FLAG_EX);
	}

	kfree_sensitive(md->private_data);
	md->private_data = NULL;

	md->mtk_dev->ccci_md = NULL;
	kfree_sensitive(md);
	modem_sys[0] = NULL;

	return 0;
}
