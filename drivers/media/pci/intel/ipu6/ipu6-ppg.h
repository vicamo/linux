/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (C) 2018 Intel Corporation
 */

#ifndef IPU6_PPG_H
#define IPU6_PPG_H

#include "ipu-psys.h"

int ipu_psys_ppg_get_bufset(struct ipu_psys_kcmd *kcmd,
			    struct ipu_psys_ppg *kppg);
struct ipu_psys_kcmd *ipu_psys_ppg_get_stop_kcmd(struct ipu_psys_ppg *kppg);
void ipu_psys_scheduler_update_list(struct ipu_psys_ppg *kppg, bool add,
				    bool start);
int ipu_psys_ppg_start(struct ipu_psys_ppg *kppg);
int ipu_psys_ppg_resume(struct ipu_psys_ppg *kppg);
int ipu_psys_ppg_stop(struct ipu_psys_ppg *kppg);
int ipu_psys_ppg_suspend(struct ipu_psys_ppg *kppg);
void ipu_psys_ppg_complete(struct ipu_psys *psys, struct ipu_psys_ppg *kppg);
bool ipu_psys_ppg_enqueue_bufsets(struct ipu_psys_ppg *kppg);

#endif /* IPU6_PPG_H */
