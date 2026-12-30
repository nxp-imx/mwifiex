/** @file moal_llde.h
 *
 * @brief This file contains the Dynamic LLDE specific declarations.
 *
 *
 * Copyright 2026 NXP
 *
 * NXP CONFIDENTIAL
 * The source code contained or described herein and all documents related to
 * the source code (Materials) are owned by NXP, its
 * suppliers and/or its licensors. Title to the Materials remains with NXP,
 * its suppliers and/or its licensors. The Materials contain
 * trade secrets and proprietary and confidential information of NXP, its
 * suppliers and/or its licensors. The Materials are protected by worldwide
 * copyright and trade secret laws and treaty provisions. No part of the
 * Materials may be used, copied, reproduced, modified, published, uploaded,
 * posted, transmitted, distributed, or disclosed in any way without NXP's prior
 * express written permission.
 *
 * No license under any patent, copyright, trade secret or other intellectual
 * property right is granted to or conferred upon you by disclosure or delivery
 * of the Materials, either expressly, by implication, inducement, estoppel or
 * otherwise. Any license under such intellectual property rights must be
 * express and approved by NXP in writing.
 *
 *  Alternatively, this software may be distributed under the terms of GPL v2.
 *  SPDX-License-Identifier:    GPL-2.0
 *
 */

#ifndef _MOAL_LLDE_H_
// coverity[misra_c_2012_rule_21_1_violation:SUPPRESS]
#define _MOAL_LLDE_H_

#include "moal_main.h"

/** 64 buckets by default */
#define AP_PS_HASH_BITS 6
/** sample every 100 ms */
#define AP_PS_SAMPLE_MS 100
/** packets-per-sample to enable feature */
#define AP_PS_ENABLE_THRESH 10
/** evict STA not seen for 60s by default */
#define AP_PS_EVICT_AGE_MS 60000

struct llde_sta {
	/** key: station MAC */
	u8 sta_addr[ETH_ALEN];
	/** last observed counter */
	u64 cur_pkt_count;
	/** logical feature state */
	bool feature_enabled;
	/** jiffies of last observed packet (update path) */
	unsigned long last_seen_jiffies;
	struct hlist_node hnode;
};

struct llde_pkt_sampler {
	DECLARE_HASHTABLE(table, AP_PS_HASH_BITS);
	/** protects table and per-entry updates */
	spinlock_t lock;
	/** sampling timer worker */
	struct delayed_work work;
	/** Time interval to run work */
	unsigned int sample_interval_ms;
	/** Threshold to enable feature */
	unsigned int enable_threshold;
	/** idle timeout before eviction */
	unsigned int evict_age_ms;
	moal_private *priv;
};

int woal_llde_init(moal_private *priv);
void woal_llde_start(struct llde_pkt_sampler *ps);
void woal_llde_sta_update_pkt(struct llde_pkt_sampler *ps, const u8 *sta_addr);
void woal_llde_work(struct work_struct *work);
void woal_llde_sta_del(struct llde_pkt_sampler *ps, const u8 *sta_addr);
void woal_llde_stop(struct llde_pkt_sampler *ps);
#endif /* _MOAL_LLDE_H_ */
