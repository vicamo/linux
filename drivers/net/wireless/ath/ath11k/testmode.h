/* SPDX-License-Identifier: BSD-3-Clause-Clear */
/*
 * Copyright (c) 2018-2019 The Linux Foundation. All rights reserved.
 */

#include "core.h"
#include "ahb.h"

#define FTM_MODE_RESET_TIMEOUT_HZ (10 * HZ)

#ifdef CONFIG_NL80211_TESTMODE

bool ath11k_wmi_tm_event_unsegmented(struct ath11k_base *ab, u32 cmd_id,
				     struct sk_buff *skb);
bool ath11k_process_tm_event(struct ath11k_base *ab, u32 cmd_id,
			     const struct wmi_ftm_event_msg *ftm_msg,
			     u16 length);
int ath11k_tm_cmd(struct ieee80211_hw *hw, struct ieee80211_vif *vif,
		  void *data, int len);

#else

static inline bool ath11k_wmi_tm_event_unsegmented(struct ath11k_base *ab,
						   u32 cmd_id,
						   struct sk_buff *skb)
{
	return false;
}

static inline bool ath11k_process_tm_event(struct ath11k_base *ab, u32 cmd_id,
					   const struct wmi_ftm_event_msg *msg,
					   u16 length)
{
	return false;
}

static inline int ath11k_tm_cmd(struct ieee80211_hw *hw,
				struct ieee80211_vif *vif,
				void *data, int len)
{
	return 0;
}

#endif
