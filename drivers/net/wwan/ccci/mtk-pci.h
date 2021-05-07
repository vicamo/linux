/* SPDX-License-Identifier: GPL-2.0
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __MTK_PCI_H__
#define __MTK_PCI_H__

#include <linux/pci.h>

#include "chip_def.h"
struct mtk_pci_dev;
#include "mtk-pcie-mac.h"
#include "mtk-pci-ext.h"

#define MTK_PCI_DRIVER_NAME	"mtk_bus_driver"
#define MTK_PCI_IRQ_DESCR "mtk_pcie_irq"
#define MTK_PCI_WQ_DESCR "mtk_pcie_wq"
#define MTK_PCI_MSIX_IRQ_DESCR "mtk_pcie_msix_irq"
/* offset 0x9, 3 bytes */
#define PCI_CLASS_MTK_DEVICE    PCI_CLASS_MTK_DEVICE_CHIP
/* offset 0x0, 2 bytes */
#define PCI_VENDOR_ID_TEST      PCI_VENDOR_ID_TEST_CHIP
/* offset 0x2, 2 byte */
#define PCI_DEVICE_ID_TEST      PCI_DEVICE_ID_TEST_CHIP

#define MTK_PCI_DEVICE_ID_M8X75    (0x4D75)

#define LINK_RETRAIN_TIMEOUT HZ
#define MTK_PCIE_IRQ_COUNT		32

extern bool l_res_lock_enable;
extern bool runtime_detect_enable;
extern unsigned short runtime_idle_delay;
extern u32 suspend_wait_timeout;
extern u32 resume_wait_timeout;
extern u32 suspend_wait_timeout_sap;
extern u32 resume_wait_timeout_sap;
extern u32 l_res_polling_period;
extern u32 l_res_polling_max;
extern bool l_res_delayed_unlock;
extern u32 l_res_delayed_unlock_timeout;
extern bool pm_suspend_enable;
extern bool l1ss_state_logging;
extern bool suspend_direct_complete;
extern bool pci_cap_debug_enable;
extern bool d3l2_force_dsw;
extern bool rpm_resume_set_powerstate;

enum mtk_pcie_state_t {
	__PCIE_EP2RC_SW_INT,
	__PCIE_A_ATR_INT,
	__PCIE_P_ATR_INT,
	__PCIE_SERVICE_SCHED,
	__PCIE_AT_RECEIVE_RESULT_ERR,
};

enum mtk_pcie_event_t {
	__PCIE_EVENT_L3ENTER,
	__PCIE_EVENT_L3EXIT,
};

struct mtk_pci_driver {
	const char	*description;
	const char	*irq_descr;
	/* irq handler */
	irqreturn_t	(*isr)(int irq, void *__res);
};

typedef u32 mtk_l_res_t;
#define L_RES_USER_CTRL		((mtk_l_res_t)0)
#define L_RES_USER_RESERVE	((mtk_l_res_t)1)
#define L_RES_USER_DATA		((mtk_l_res_t)2)
#define L_RES_USER_MHCCIF	((mtk_l_res_t)3)
#define L_RES_USER_PM		((mtk_l_res_t)4)
#define L_RES_USER_MAX		((mtk_l_res_t)255)

typedef u32 mtk_resume_reg_state_t;
#define PM_RESUME_REG_STATE_L3		((mtk_resume_reg_state_t)0)
#define PM_RESUME_REG_STATE_L1		((mtk_resume_reg_state_t)1)
#define PM_RESUME_REG_STATE_INIT	((mtk_resume_reg_state_t)2)
#define PM_RESUME_REG_STATE_EXP		((mtk_resume_reg_state_t)3)
#define PM_RESUME_REG_STATE_L2		((mtk_resume_reg_state_t)4)
#define PM_RESUME_REG_STATE_L2_EXP	((mtk_resume_reg_state_t)5)

#define PM_ENTITY_KEY_CTRL	(1U)	/* Control Path */
#define PM_ENTITY_KEY_CTRL2	(2U)	/* Control Path */
#define PM_ENTITY_KEY_DATA	(3U)	/* Data Path */
#define PM_ENTITY_KEY_RESERVE0	(4U)	/* Reserved */
#define PM_ENTITY_KEY_RESERVE1	(5U)	/* Reserved */

#define PM_RESUME_HEADER	0x52450000
#define PM_SUSPEND_HEADER	0x53550000

#define mtk_pcie_set_msix_mask_all(pbase)	\
		REG_SET(MTK_IMASK_HOST_MSIX_CLR_GRP0_0(pbase), 0xFF000000)

/* struct md_pm_entity - MTK PCIE device Power Management Entity
 *	Use self defined suspend callbacks
 *	instead of dev_pm_ops for each PM entity
 * @entity:	List of PM Entities.
 * @suspend: Called by MTK PCI Driver's PM FWK,
 *	before send PM_D3_Enter_REQ to device
 * @suspend_late: Called by MTK PCI Driver's PM FWK,
 *	after get PM_D3_Enter_ACK from device
 * @resume_early: Called by MTK PCI Driver's PM FWK,
 *	before send PM_D3_Exit_REQ to device
 * @resume: Called by MTK PCI Driver's PM FWK,
 *	after get PM_D3_Exit_ACK from device
 * @key: Unique number represents one PM Entity
 */
struct md_pm_entity {
	struct list_head entity;
	int (*suspend)(struct mtk_pci_dev *mtk_dev, void *entity_param);
	int (*suspend_late)(struct mtk_pci_dev *mtk_dev, void *entity_param);
	int (*resume_early)(struct mtk_pci_dev *mtk_dev, void *entity_param);
	int (*resume)(struct mtk_pci_dev *mtk_dev, void *entity_param);
	unsigned int		key;
	void			*entity_param;
};

struct mtk_pci_dev {
	int			irq;			/* irq allocated */
	void __iomem		*regs;			/* device memory/io */
	void __iomem		*mem[3];		/* device memory/io */
	u64			resource_start[3];	/* memory/io resource start */
	u64			resource_len[3];	/* memory/io resource length */
	unsigned long		state[1];		/* device state */
	spinlock_t		lock;			/* lock */
	int			irq_count;
	int			msix_merged;
	struct mtk_pci_isr_res	*msix_res;
	mtk_pci_intr_callback	intr_callback[EXT_INT_NUM];
	void			*callback_param[EXT_INT_NUM];
	mtk_pci_sw_intr_callback mhccif_callback[EXT_INT_NUM]; /* mhccif int callback */
	u32			mhccif_bitmask[EXT_INT_NUM];
	void			*mhccif_callback_param[EXT_INT_NUM];
	mtk_pci_event_callback	event_callback;
	void			*event_callback_param;
	struct pci_dev		*pdev;
	struct mtk_pci_driver	*driver;
	struct work_struct	service_task;
	struct mtk_addr_base	base_addr;
	struct kobject		pcie_kobj;
	struct workqueue_struct	*pcie_isr_wq;
	char			strirqbdf[64];
	void			*ccci_md;

#ifdef CONFIG_PM
	/* Low Power Items */
	struct list_head	md_pm_entities;
	spinlock_t		md_pm_lock;		/* protects PCI resource lock */
	struct mutex		md_pm_entity_mtx;	/* protects md_pm_entities list */
	atomic_t		l_res_lock_count;	/* PCIE L1.2 lock counter */
	struct completion	l_res_acquire;
	struct completion	pm_suspend_ack;
	struct completion	pm_resume_ack;
	struct completion	pm_suspend_ack_sap;
	struct completion	pm_resume_ack_sap;
	atomic_t		md_pm_init_done;
	atomic_t		md_pm_resumed;
	struct delayed_work	pm_resume_check;
	u32			pm_resume_check_count;
	struct delayed_work	l_res_unlock_work;
	atomic_t		pm_counter;
#endif

	struct ccmni_ctl_block	*ccmni_ctlb;
	bool			mtk_pcie_probe_done;
	bool			mhccif_init_done;
	bool			hp_enable;
	u32			pm_enabled:1;
	atomic_t		rgu_pci_irq_en;
};

int mtk_register_pci(void);
void mtk_unregister_pci(void);
struct pci_driver *mtk_pci_get_drv(void);
int mtk_pci_l_resource_lock(struct mtk_pci_dev *mtk_dev, mtk_l_res_t lock_user);
int mtk_pci_l_resource_unlock(struct mtk_pci_dev *mtk_dev, mtk_l_res_t lock_user);
void mtk_pci_l_resource_wait_complete(struct mtk_pci_dev *mtk_dev, mtk_l_res_t lock_user);
/* Non-blocking function for interrupt context to check the wait status
 * return value:
 * @true, wait is completed
 * @false, wait is in progress
 */
bool mtk_pci_l_resource_try_wait_complete(struct mtk_pci_dev *mtk_dev, mtk_l_res_t lock_user);
#ifdef CONFIG_PM
int mtk_pci_pm_entity_register(struct mtk_pci_dev *mtk_dev, struct md_pm_entity *pm_entity);
int mtk_pci_pm_entity_unregister(struct mtk_pci_dev *mtk_dev, struct md_pm_entity *pm_entity);
int mtk_pci_pm_init_late(struct mtk_pci_dev *mtk_dev);
void mtk_pci_pm_exp_detected(struct mtk_pci_dev *mtk_dev);
#endif
int mtk_pm_runtime_get(struct mtk_pci_dev *mtk_dev);
int mtk_pm_runtime_get_sync(struct mtk_pci_dev *mtk_dev);
int mtk_pm_runtime_put(struct mtk_pci_dev *mtk_dev);
int mtk_pm_runtime_put_sync(struct mtk_pci_dev *mtk_dev);
void mtk_pci_read_pcistate_regs(struct mtk_pci_dev *mtk_dev);

#endif /* __MTK_PCI_H__ */
