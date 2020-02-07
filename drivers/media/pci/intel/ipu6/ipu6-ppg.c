// SPDX-License-Identifier: GPL-2.0
// Copyright (C) 2019 Intel Corporation

#include <linux/module.h>
#include <linux/pm_runtime.h>

#include <asm/cacheflush.h>

#include "ipu6-ppg.h"

static bool enable_suspend_resume;
module_param(enable_suspend_resume, bool, 0664);
MODULE_PARM_DESC(enable_suspend_resume, "enable fw ppg suspend/resume api");

static struct ipu_psys_kcmd *
ipu_psys_ppg_get_kcmd(struct ipu_psys_ppg *kppg, enum ipu_psys_cmd_state state)
{
	struct ipu_psys_kcmd *kcmd;

	if (list_empty(&kppg->kcmds_drv_list))
		return NULL;

	list_for_each_entry(kcmd, &kppg->kcmds_drv_list, list) {
		if (kcmd->state == state)
			return kcmd;
	}

	return NULL;
}

struct ipu_psys_kcmd *ipu_psys_ppg_get_stop_kcmd(struct ipu_psys_ppg *kppg)
{
	struct ipu_psys_kcmd *kcmd;

	mutex_lock(&kppg->mutex);
	if (!list_empty(&kppg->kcmds_fw_list)) {
		list_for_each_entry(kcmd, &kppg->kcmds_fw_list, list) {
			if (kcmd->state == KCMD_STATE_PPG_STOP) {
				mutex_unlock(&kppg->mutex);
				return kcmd;
			}
		}
	}
	mutex_unlock(&kppg->mutex);

	return NULL;
}

static struct ipu_psys_buffer_set *
__get_buf_set(struct ipu_psys_fh *fh, size_t buf_set_size)
{
	struct ipu_psys_buffer_set *kbuf_set;
	struct ipu_psys_scheduler *sched = &fh->sched;

	mutex_lock(&sched->bs_mutex);
	list_for_each_entry(kbuf_set, &sched->buf_sets, list) {
		if (!kbuf_set->buf_set_size &&
		    kbuf_set->size >= buf_set_size) {
			kbuf_set->buf_set_size = buf_set_size;
			mutex_unlock(&sched->bs_mutex);
			return kbuf_set;
		}
	}

	mutex_unlock(&sched->bs_mutex);
	/* no suitable buffer available, allocate new one */
	kbuf_set = kzalloc(sizeof(*kbuf_set), GFP_KERNEL);
	if (!kbuf_set)
		return NULL;

	kbuf_set->kaddr = dma_alloc_attrs(&fh->psys->adev->dev,
					  buf_set_size, &kbuf_set->dma_addr,
					  GFP_KERNEL, DMA_ATTR_NON_CONSISTENT);
	if (!kbuf_set->kaddr) {
		kfree(kbuf_set);
		return NULL;
	}

	kbuf_set->buf_set_size = buf_set_size;
	kbuf_set->size = buf_set_size;
	mutex_lock(&sched->bs_mutex);
	list_add(&kbuf_set->list, &sched->buf_sets);
	mutex_unlock(&sched->bs_mutex);

	return kbuf_set;
}

static struct ipu_psys_buffer_set *
ipu_psys_create_buffer_set(struct ipu_psys_kcmd *kcmd,
			   struct ipu_psys_ppg *kppg)
{
	struct ipu_psys_fh *fh = kcmd->fh;
	struct ipu_psys *psys = fh->psys;
	struct ipu_psys_buffer_set *kbuf_set;
	size_t buf_set_size;
	u32 *keb;

	buf_set_size = ipu_fw_psys_ppg_get_buffer_set_size(kcmd);

	kbuf_set = __get_buf_set(fh, buf_set_size);
	if (!kbuf_set)
		goto error;

	kbuf_set->buf_set = ipu_fw_psys_ppg_create_buffer_set(kcmd,
							      kbuf_set->kaddr,
	0);

	ipu_fw_psys_ppg_buffer_set_vaddress(kbuf_set->buf_set,
					    kbuf_set->dma_addr);
	keb = kcmd->kernel_enable_bitmap;
	ipu_fw_psys_ppg_buffer_set_set_kernel_enable_bitmap(kbuf_set->buf_set,
							    keb);

	return kbuf_set;
error:
	dev_err(&psys->adev->dev, "failed to create buffer set\n");
	return NULL;
}

int ipu_psys_ppg_get_bufset(struct ipu_psys_kcmd *kcmd,
			    struct ipu_psys_ppg *kppg)
{
	struct ipu_psys *psys = kppg->fh->psys;
	struct ipu_psys_buffer_set *kbuf_set;
	size_t buf_set_size;
	unsigned int i;
	int ret;

	buf_set_size = ipu_fw_psys_ppg_get_buffer_set_size(kcmd);

	kbuf_set = ipu_psys_create_buffer_set(kcmd, kppg);
	if (!kbuf_set) {
		ret = -EINVAL;
		goto error;
	}
	kcmd->kbuf_set = kbuf_set;
	kbuf_set->kcmd = kcmd;

	for (i = 0; i < kcmd->nbuffers; i++) {
		struct ipu_fw_psys_terminal *terminal;
		u32 buffer;

		terminal = ipu_fw_psys_pg_get_terminal(kcmd, i);
		if (!terminal)
			continue;

		buffer = (u32)kcmd->kbufs[i]->dma_addr +
				    kcmd->buffers[i].data_offset;

		ret = ipu_fw_psys_ppg_set_buffer_set(kcmd, terminal, i, buffer);
		if (ret) {
			dev_err(&psys->adev->dev, "Unable to set bufset\n");
			goto error;
		}
	}

	/*
	 * Be sure the lastest change flushed to memory as buf_set content
	 * was changed when creating, such as terminal enable bitmap,
	 * ipu_address, etc.
	 */
	clflush_cache_range(kbuf_set->buf_set, buf_set_size);

	return 0;

error:
	dev_err(&psys->adev->dev, "failed to get buffer set\n");
	return ret;
}

void ipu_psys_ppg_complete(struct ipu_psys *psys, struct ipu_psys_ppg *kppg)
{
	u8 queue_id;

	if (!psys || !kppg)
		return;

	mutex_lock(&kppg->mutex);
	if (kppg->state == PPG_STATE_STOPPING) {
		unsigned long flags;
		struct ipu_psys_kcmd tmp_kcmd = {
			.kpg = kppg->kpg,
		};

		kppg->state = PPG_STATE_STOPPED;
		ipu_psys_free_resources(&kppg->kpg->resource_alloc,
					&psys->resource_pool_running);
		queue_id = ipu_fw_psys_ppg_get_base_queue_id(&tmp_kcmd);
		ipu_psys_free_cmd_queue_resource(&psys->resource_pool_running,
						 queue_id);
		spin_lock_irqsave(&psys->pgs_lock, flags);
		kppg->kpg->pg_size = 0;
		spin_unlock_irqrestore(&psys->pgs_lock, flags);
		pm_runtime_put(&psys->adev->dev);
	} else {
		if (kppg->state == PPG_STATE_SUSPENDING) {
			if (!enable_suspend_resume)
				kppg->state = (PPG_STATE_STOPPED |
					       PPG_STATE_SUSPENDED);
			else
				kppg->state = PPG_STATE_SUSPENDED;
			ipu_psys_free_resources(&kppg->kpg->resource_alloc,
						&psys->resource_pool_running);
		} else if (kppg->state == PPG_STATE_RESUMING) {
			if (!enable_suspend_resume)
				kppg->state = (PPG_STATE_RESUMED |
					       PPG_STATE_STARTED);
			else
				kppg->state = PPG_STATE_RESUMED;
		}
		/* Kick l-scheduler thread */
		atomic_set(&psys->wakeup_count, 1);
		wake_up_interruptible(&psys->sched_cmd_wq);
	}
	mutex_unlock(&kppg->mutex);
}

int ipu_psys_ppg_start(struct ipu_psys_ppg *kppg)
{
	struct ipu_psys *psys = kppg->fh->psys;
	struct ipu_psys_kcmd *kcmd = ipu_psys_ppg_get_kcmd(kppg,
						KCMD_STATE_PPG_START);
	unsigned int i;
	int ret;

	if (!kcmd) {
		dev_err(&psys->adev->dev, "failed to find start kcmd!\n");
		return -EINVAL;
	}

	dev_dbg(&psys->adev->dev, "start ppg id %d, addr 0x%p\n",
		ipu_fw_psys_pg_get_id(kcmd), kppg);

	kppg->state = PPG_STATE_STARTING;
	for (i = 0; i < kcmd->nbuffers; i++) {
		struct ipu_fw_psys_terminal *terminal;

		terminal = ipu_fw_psys_pg_get_terminal(kcmd, i);
		if (!terminal)
			continue;

		ret = ipu_fw_psys_terminal_set(terminal, i, kcmd, 0,
					       kcmd->buffers[i].len);
		if (ret) {
			dev_err(&psys->adev->dev, "Unable to set terminal\n");
			goto error;
		}
	}

	ret = ipu_fw_psys_pg_submit(kcmd);
	if (ret) {
		dev_err(&psys->adev->dev, "failed to submit kcmd!\n");
		goto error;
	}

	ret = ipu_psys_allocate_resources(&psys->adev->dev,
					  kcmd->kpg->pg,
					  kcmd->pg_manifest,
					  &kcmd->kpg->resource_alloc,
					  &psys->resource_pool_running);
	if (ret) {
		dev_err(&psys->adev->dev, "alloc resources failed!\n");
		return ret;
	}

	ret = pm_runtime_get_sync(&psys->adev->dev);
	if (ret < 0) {
		dev_err(&psys->adev->dev, "failed to power on psys\n");
		pm_runtime_put_noidle(&psys->adev->dev);
		return ret;
	}

	ret = ipu_psys_kcmd_start(psys, kcmd);
	if (ret)
		return ret;

	kppg->state = PPG_STATE_STARTED;
	list_move_tail(&kcmd->list, &kppg->kcmds_fw_list);
	ipu_psys_kcmd_complete(psys, kcmd, 0);

	return 0;

error:
	dev_err(&psys->adev->dev, "failed to start ppg\n");
	return ret;
}

int ipu_psys_ppg_resume(struct ipu_psys_ppg *kppg)
{
	struct ipu_psys *psys = kppg->fh->psys;
	struct ipu_psys_kcmd tmp_kcmd = {
		.kpg = kppg->kpg,
		.fh = kppg->fh,
	};
	int ret;

	dev_dbg(&psys->adev->dev, "resume ppg id %d, addr 0x%p\n",
		ipu_fw_psys_pg_get_id(&tmp_kcmd), kppg);

	kppg->state = PPG_STATE_RESUMING;
	if (enable_suspend_resume) {
		ret = ipu_psys_allocate_resources(&psys->adev->dev,
						  kppg->kpg->pg,
						  kppg->manifest,
						  &kppg->kpg->resource_alloc,
						  &psys->resource_pool_running);
		if (ret) {
			dev_err(&psys->adev->dev, "failed to allocate res\n");
			return -EIO;
		}

		ret = ipu_fw_psys_ppg_resume(&tmp_kcmd);
		if (ret) {
			dev_err(&psys->adev->dev, "failed to resume ppg\n");
			return -EIO;
		}
	} else {
		kppg->kpg->pg->state = IPU_FW_PSYS_PROCESS_GROUP_READY;
		ret = ipu_fw_psys_pg_submit(&tmp_kcmd);
		if (ret) {
			dev_err(&psys->adev->dev, "failed to submit kcmd!\n");
			return ret;
		}

		ret = ipu_psys_allocate_resources(&psys->adev->dev,
						  kppg->kpg->pg,
						  kppg->manifest,
						  &kppg->kpg->resource_alloc,
						  &psys->resource_pool_running);
		if (ret) {
			dev_err(&psys->adev->dev, "failed to allocate res\n");
			return ret;
		}

		ret = ipu_psys_kcmd_start(psys, &tmp_kcmd);
		if (ret) {
			dev_err(&psys->adev->dev, "failed to start kcmd!\n");
			return ret;
		}
	}
	kppg->state = PPG_STATE_RESUMED;

	return ret;
}

int ipu_psys_ppg_stop(struct ipu_psys_ppg *kppg)
{
	struct ipu_psys_kcmd *kcmd = ipu_psys_ppg_get_kcmd(kppg,
							   KCMD_STATE_PPG_STOP);
	struct ipu_psys *psys = kppg->fh->psys;
	struct ipu_psys_kcmd kcmd_temp;
	int ppg_id, ret = 0;

	if (kcmd) {
		list_move_tail(&kcmd->list, &kppg->kcmds_fw_list);
	} else {
		dev_dbg(&psys->adev->dev, "Exceptional stop happened!\n");
		kcmd_temp.kpg = kppg->kpg;
		kcmd_temp.fh = kppg->fh;
		kcmd = &kcmd_temp;
		/* delete kppg in start list to avoid this ppg resuming */
		ipu_psys_scheduler_update_list(kppg, false, false);
	}

	ppg_id = ipu_fw_psys_pg_get_id(kcmd);
	dev_dbg(&psys->adev->dev, "stop ppg(%d, addr 0x%p)\n", ppg_id, kppg);

	if (kppg->state & PPG_STATE_SUSPENDED) {
		dev_dbg(&psys->adev->dev, "need resume before stop!\n");
		kcmd_temp.kpg = kppg->kpg;
		kcmd_temp.fh = kppg->fh;
		ret = ipu_fw_psys_ppg_resume(&kcmd_temp);
		if (ret)
			dev_err(&psys->adev->dev,
				"ppg(%d) failed to resume\n", ppg_id);
	}
	kppg->state = PPG_STATE_STOPPING;
	ret = ipu_fw_psys_pg_abort(kcmd);
	if (ret)
		dev_err(&psys->adev->dev, "ppg(%d) failed to abort\n", ppg_id);

	return ret;
}

int ipu_psys_ppg_suspend(struct ipu_psys_ppg *kppg)
{
	struct ipu_psys *psys = kppg->fh->psys;
	struct ipu_psys_kcmd tmp_kcmd = {
		.kpg = kppg->kpg,
		.fh = kppg->fh,
	};
	int ppg_id = ipu_fw_psys_pg_get_id(&tmp_kcmd);
	int ret = 0;

	dev_dbg(&psys->adev->dev, "suspend ppg(%d, addr 0x%p)\n", ppg_id, kppg);

	kppg->state = PPG_STATE_SUSPENDING;
	if (enable_suspend_resume)
		ret = ipu_fw_psys_ppg_suspend(&tmp_kcmd);
	else
		ret = ipu_fw_psys_pg_abort(&tmp_kcmd);
	if (ret)
		dev_err(&psys->adev->dev, "failed to %s ppg(%d)\n",
			enable_suspend_resume ? "suspend" : "stop", ret);

	return ret;
}

static bool ipu_psys_ppg_is_bufset_existing(struct ipu_psys_ppg *kppg)
{
	bool existed;

	if (!list_empty(&kppg->kcmds_drv_list))
		existed =  true;
	else
		existed = false;

	return existed;
}

/*
 * TODO: Add comments here, explain the return value.
 */
bool ipu_psys_ppg_enqueue_bufsets(struct ipu_psys_ppg *kppg)
{
	struct ipu_psys_kcmd *kcmd, *kcmd0;
	struct ipu_psys *psys = kppg->fh->psys;
	bool need_resume = false;

	mutex_lock(&kppg->mutex);
	if (ipu_psys_ppg_is_bufset_existing(kppg)) {
		if ((kppg->state & (PPG_STATE_STARTED |
				    PPG_STATE_RESUMED |
				    PPG_STATE_RUNNING))) {
			list_for_each_entry_safe(kcmd, kcmd0,
						 &kppg->kcmds_drv_list, list) {
				int ret;

				if (kcmd->state != KCMD_STATE_PPG_ENQUEUE)
					continue;
				ret = ipu_fw_psys_ppg_enqueue_bufs(kcmd);
				if (ret) {
					dev_err(&psys->adev->dev,
						"kppg 0x%p fail to qbufset %d",
						kppg, ret);
					break;
				}
				list_move_tail(&kcmd->list,
					       &kppg->kcmds_fw_list);
				dev_dbg(&psys->adev->dev,
					"kppg %d %p queue kcmd 0x%p fh 0x%p\n",
					ipu_fw_psys_pg_get_id(kcmd),
					kppg, kcmd, kcmd->fh);
			}
		} else if (kppg->state & PPG_STATE_SUSPENDED) {
			dev_dbg(&psys->adev->dev, "resume kppg 0x%p\n", kppg);
			kppg->state = PPG_STATE_RESUME;
			need_resume = true;
		}
	}
	mutex_unlock(&kppg->mutex);

	return need_resume;
}
