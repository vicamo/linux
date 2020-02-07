// SPDX-License-Identifier: GPL-2.0
// Copyright (C) 2018 Intel Corporation

#include "ipu-psys.h"
#include "ipu6-ppg.h"

static LIST_HEAD(start_list);
static LIST_HEAD(stop_list);
static DEFINE_MUTEX(sched_list_lock);

static bool is_kppg_in_list(struct ipu_psys_ppg *kppg, struct list_head *head)
{
	struct ipu_psys_ppg *tmp;

	list_for_each_entry(tmp, head, sched_list) {
		if (kppg == tmp)
			return true;
	}

	return false;
}

void ipu_psys_scheduler_update_list(struct ipu_psys_ppg *kppg, bool add,
				    bool start)
{
	int cur_pri = kppg->pri_base + kppg->pri_dynamic;
	struct list_head *list = start ? &start_list : &stop_list;
	struct ipu_psys *psys = kppg->fh->psys;
	struct ipu_psys_ppg *tmp0, *tmp1;
	bool found = false;

	dev_dbg(&psys->adev->dev,
		"%s in %s list, kppg(%d 0x%p) state %d prio(%d %d) fh 0x%p\n",
		add ? "add" : "delete", start ? "start" : "stop",
		kppg->kpg->pg->ID, kppg, kppg->state,
		kppg->pri_base, kppg->pri_dynamic, kppg->fh);

	mutex_lock(&sched_list_lock);
	if (list_empty(list)) {
		if (add)
			list_add(&kppg->sched_list, list);
		else
			dev_dbg(&psys->adev->dev, "sched list is empty\n");
		mutex_unlock(&sched_list_lock);
		return;
	}

	if (add && is_kppg_in_list(kppg, list)) {
		dev_dbg(&psys->adev->dev, "kppg already in list\n");
		mutex_unlock(&sched_list_lock);
		return;
	}

	list_for_each_entry_safe(tmp0, tmp1, list, sched_list) {
		int tmp_pri = tmp0->pri_base + tmp0->pri_dynamic;

		dev_dbg(&psys->adev->dev,
			"found kppg(%d 0x%p), state %d pri(%d %d) fh 0x%p\n",
			tmp0->kpg->pg->ID, tmp0, tmp0->state,
			tmp0->pri_base, tmp0->pri_dynamic, tmp0->fh);
		if (add) {
			if (start && tmp_pri > cur_pri) {
				list_add(&kppg->sched_list,
					 tmp0->sched_list.prev);
				found = true;
				break;
			} else if (!start && tmp_pri < cur_pri) {
				list_add(&kppg->sched_list,
					 tmp0->sched_list.prev);
				found = true;
				break;
			}
		} else {
			if (kppg == tmp0) {
				list_del(&tmp0->sched_list);
				break;
			}
		}
	}

	if (add && !found)
		list_add_tail(&kppg->sched_list, list);
	mutex_unlock(&sched_list_lock);
}

static int ipu_psys_detect_resource_contention(struct ipu_psys_ppg *kppg)
{
	struct ipu_psys_resource_pool try_res_pool;
	struct ipu_psys *psys = kppg->fh->psys;
	int ret;

	if (kppg->state == PPG_STATE_STARTED ||
	    kppg->state == PPG_STATE_RUNNING ||
	    kppg->state == PPG_STATE_RESUMED)
		return 0;

	ret = ipu_psys_resource_pool_init(&try_res_pool);
	if (ret < 0) {
		dev_err(&psys->adev->dev, "unable to alloc pg resources\n");
		WARN_ON(1);
		return ret;
	}

	ipu_psys_resource_copy(&psys->resource_pool_running, &try_res_pool);
	ret = ipu_psys_try_allocate_resources(&psys->adev->dev,
					      kppg->kpg->pg,
					      kppg->manifest,
					      &try_res_pool);

	ipu_psys_resource_pool_cleanup(&try_res_pool);

	return ret;
}

static void ipu_psys_scheduler_ppg_sort(struct ipu_psys *psys, bool *stopping)
{
	struct ipu_psys_ppg *kppg;
	struct ipu_psys_scheduler *sched;
	struct ipu_psys_fh *fh;

	list_for_each_entry(fh, &psys->fhs, list) {
		mutex_lock(&fh->mutex);
		sched = &fh->sched;

		if (list_empty(&sched->ppgs)) {
			mutex_unlock(&fh->mutex);
			continue;
		}

		list_for_each_entry(kppg, &sched->ppgs, list) {
			mutex_lock(&kppg->mutex);
			if (kppg->state == PPG_STATE_START ||
			    kppg->state == PPG_STATE_RESUME) {
				ipu_psys_scheduler_update_list(kppg, true,
							       true);
			} else if (kppg->state == PPG_STATE_STARTED ||
				   kppg->state == PPG_STATE_RESUMED ||
				   kppg->state == PPG_STATE_RUNNING) {
				ipu_psys_scheduler_update_list(kppg, true,
							       false);
			} else if (kppg->state == PPG_STATE_SUSPENDING ||
				   kppg->state == PPG_STATE_STOPPING) {
				/* there are some suspending/stopping ppgs */
				*stopping = true;
			} else if (kppg->state == PPG_STATE_RESUMING ||
				   kppg->state == PPG_STATE_STARTING) {
				   /* how about kppg are resuming/starting? */
			}
			mutex_unlock(&kppg->mutex);
		}
		mutex_unlock(&fh->mutex);
	}
}

static void ipu_psys_scheduler_update_start_ppg_priority(void)
{
	struct ipu_psys_ppg *kppg;

	mutex_lock(&sched_list_lock);
	if (!list_empty(&start_list))
		list_for_each_entry(kppg, &start_list, sched_list)
			kppg->pri_dynamic--;
	mutex_unlock(&sched_list_lock);
}

static int ipu_psys_scheduler_switch_ppg(struct ipu_psys *psys)
{
	struct ipu_psys_ppg *kppg;

	mutex_lock(&sched_list_lock);
	if (list_empty(&stop_list)) {
		/* some ppgs are RESUMING/STARTING */
		dev_dbg(&psys->adev->dev, "no candidated stop ppg\n");
		mutex_unlock(&sched_list_lock);
		return -1;
	}
	kppg = list_first_entry(&stop_list, struct ipu_psys_ppg, sched_list);
	mutex_unlock(&sched_list_lock);

	mutex_lock(&kppg->mutex);
	if (!(kppg->state & PPG_STATE_STOP))
		kppg->state = PPG_STATE_SUSPEND;
	mutex_unlock(&kppg->mutex);

	return 0;
}

/*
 * search all kppgs and sort them into start_list and stop_list, alway start
 * first kppg(high priority) in start_list;
 * if there is resource contention, it would switch kppgs in stop_list
 * to suspend state one by one
 */
static bool ipu_psys_scheduler_ppg_start(struct ipu_psys *psys)
{
	struct ipu_psys_ppg *kppg;
	bool started_resched = false;
	bool stopping_existed = false;
	int ret;

	ipu_psys_scheduler_ppg_sort(psys, &stopping_existed);

	mutex_lock(&sched_list_lock);
	if (list_empty(&start_list)) {
		dev_dbg(&psys->adev->dev, "no ppg to start\n");
		mutex_unlock(&sched_list_lock);
		return false;
	}

	kppg = list_first_entry(&start_list, struct ipu_psys_ppg, sched_list);
	mutex_unlock(&sched_list_lock);

	ret = ipu_psys_detect_resource_contention(kppg);
	if (ret < 0) {
		dev_dbg(&psys->adev->dev, "ppg %d resource detect failed(%d)\n",
			kppg->kpg->pg->ID, ret);
		/*
		 * switch out other ppg in 2 cases:
		 * 1. resource contention
		 * 2. no suspending/stopping ppg
		 */
		if (ret == -ENOSPC) {
			if (!stopping_existed &&
			    !ipu_psys_scheduler_switch_ppg(psys))
				started_resched = true;
			else
				dev_dbg(&psys->adev->dev,
					"ppg is suspending/stopping\n");
		} else {
			/* TODO, what error handle for this case? */
			dev_err(&psys->adev->dev, "detect resource error\n");
		}
	} else {
		kppg->pri_dynamic = 0;

		mutex_lock(&kppg->mutex);
		if (kppg->state == PPG_STATE_START)
			ipu_psys_ppg_start(kppg);
		else
			ipu_psys_ppg_resume(kppg);
		mutex_unlock(&kppg->mutex);

		ipu_psys_scheduler_update_list(kppg, false, true);
		ipu_psys_scheduler_update_start_ppg_priority();
	}

	return started_resched;
}

static bool ipu_psys_scheduler_ppg_enqueue_bufset(struct ipu_psys *psys)
{
	struct ipu_psys_scheduler *sched;
	struct ipu_psys_ppg *kppg;
	struct ipu_psys_fh *fh;
	bool resched = false;

	list_for_each_entry(fh, &psys->fhs, list) {
		mutex_lock(&fh->mutex);
		sched = &fh->sched;
		if (list_empty(&sched->ppgs)) {
			mutex_unlock(&fh->mutex);
			continue;
		}

		list_for_each_entry(kppg, &sched->ppgs, list) {
			if (ipu_psys_ppg_enqueue_bufsets(kppg))
				resched = true;
		}
		mutex_unlock(&fh->mutex);
	}

	return resched;
}

/*
 * This function will check all kppgs within fhs, and if kppg state
 * is STOP or SUSPEND, l-scheduler will call ppg function to stop
 * or suspend it and update stop list
 */

static void ipu_psys_scheduler_ppg_halt(struct ipu_psys *psys)
{
	struct ipu_psys_scheduler *sched;
	struct ipu_psys_ppg *kppg;
	struct ipu_psys_fh *fh;

	list_for_each_entry(fh, &psys->fhs, list) {
		mutex_lock(&fh->mutex);
		sched = &fh->sched;
		if (list_empty(&sched->ppgs)) {
			mutex_unlock(&fh->mutex);
			continue;
		}

		list_for_each_entry(kppg, &sched->ppgs, list) {
			mutex_lock(&kppg->mutex);
			if (kppg->state & PPG_STATE_STOP) {
				ipu_psys_ppg_stop(kppg);
				ipu_psys_scheduler_update_list(kppg, false,
							       false);
			} else if (kppg->state == PPG_STATE_SUSPEND) {
				ipu_psys_ppg_suspend(kppg);
				ipu_psys_scheduler_update_list(kppg, false,
							       false);
			}
			mutex_unlock(&kppg->mutex);
		}
		mutex_unlock(&fh->mutex);
	}
}

static void ipu_psys_scheduler_ppg_dump(struct ipu_psys *psys)
{
	struct ipu_psys_ppg *kppg;

	mutex_lock(&sched_list_lock);
	list_for_each_entry(kppg, &start_list, sched_list) {
		dev_dbg(&psys->adev->dev,
			"start list:kppg(%d 0x%p) state %d prio(%d %d) fh 0x%p",
		kppg->kpg->pg->ID, kppg, kppg->state, kppg->pri_base,
		kppg->pri_dynamic, kppg->fh);
	}

	list_for_each_entry(kppg, &stop_list, sched_list) {
		dev_dbg(&psys->adev->dev,
			"stop list:kppg(%d 0x%p) state %d prio(%d %d) fh 0x%p",
		kppg->kpg->pg->ID, kppg, kppg->state, kppg->pri_base,
		kppg->pri_dynamic, kppg->fh);
	}
	mutex_unlock(&sched_list_lock);
}

void ipu_psys_run_next(struct ipu_psys *psys)
{
	bool need_trigger;

	/*
	 * Code below will crash if fhs is empty. Normally this
	 * shouldn't happen.
	 */
	if (list_empty(&psys->fhs)) {
		WARN_ON(1);
		return;
	}

	ipu_psys_scheduler_ppg_halt(psys);
	need_trigger = ipu_psys_scheduler_ppg_start(psys);
	need_trigger |= ipu_psys_scheduler_ppg_enqueue_bufset(psys);
	if (need_trigger) {
		dev_dbg(&psys->adev->dev, "re-trigger l-scheduler!\n");
		atomic_set(&psys->wakeup_count, 1);
		wake_up_interruptible(&psys->sched_cmd_wq);
	}
	ipu_psys_scheduler_ppg_dump(psys);
}
