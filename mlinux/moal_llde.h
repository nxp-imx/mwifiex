/** @file moal_llde.h
 *
 * @brief This file contains the Dynamic LLDE specific declarations.
 *
 *
 * Copyright 2026 NXP
 *
 * This software file (the File) is distributed by NXP
 * under the terms of the GNU General Public License Version 2, June 1991
 * (the License).  You may use, redistribute and/or modify the File in
 * accordance with the terms and conditions of the License, a copy of which
 * is available by writing to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA or on the
 * worldwide web at http://www.gnu.org/licenses/old-licenses/gpl-2.0.txt.
 *
 * THE FILE IS DISTRIBUTED AS-IS, WITHOUT WARRANTY OF ANY KIND, AND THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE
 * ARE EXPRESSLY DISCLAIMED.  The License provides additional details about
 * this warranty disclaimer.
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
