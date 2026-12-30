/** @file moal_llde.c
 *
 * @brief This file contains the major functions for Dynamic LLDE.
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

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/hashtable.h>
#include <linux/slab.h>
#include <linux/spinlock.h>
#include <linux/workqueue.h>
#include <linux/jiffies.h>
#include <linux/etherdevice.h>
#include <linux/types.h>
#include "moal_llde.h"
#include "moal_main.h"

/**
 *  @brief This functions converts ms to jiffies
 *
 *  @param ms          A pointer to milliseconds
 *
 *  @return            jiffies
 */
static inline unsigned long woal_ms_to_jiffies_ul(unsigned int ms)
{
	return msecs_to_jiffies(ms);
}

/**
 *  @brief This functions creates and init entry for sta in packet sampler table
 *
 *  @param sta_addr          A pointer to LLDE potential MAC address
 *
 *  @return                  Key
 */
static struct llde_sta *woal_llde_sta_entry_create(const u8 *sta_addr)
{
	struct llde_sta *e;

	/*
	 * Called under ps->lock (spin_lock_irqsave) from
	 * woal_llde_sta_update_pkt(), so allocation must not sleep.
	 */
	e = kzalloc(sizeof(struct llde_sta), GFP_ATOMIC);

	if (!e)
		return NULL;

	ether_addr_copy(e->sta_addr, sta_addr);
	e->feature_enabled = false;
	e->last_seen_jiffies = jiffies;
	INIT_HLIST_NODE(&e->hnode);

	return e;
}

/**
 *  @brief This functions free up memory allocated for LLDE potential sta
 *
 *  @param sta_addr          A pointer to LLDE potential MAC address
 *
 *  @return                  N/A
 */
static void woal_llde_sta_entry_free(struct llde_sta *e)
{
	kfree(e);
}

/**
 *  @brief This functions generates key from MAC
 *
 *  @param sta_addr          A pointer to LLDE potential MAC address
 *
 *  @return                  Key
 */
static inline u32 woal_llde_mac_key(const u8 *addr)
{
	u32 a, b;
	size_t n = sizeof(u32);

	memcpy(&a, addr, n);
	memcpy(&b, addr + 2, n);

	return a ^ b;
}

/**
 *  @brief This functions search for sta in packet sampler table
 *
 *  @param ps                A pointer to packet sampler
 *  @param sta_addr          A pointer to LLDE potential MAC address
 *
 *  @return                  pointer to llde sta, NULL otherwise
 */
static struct llde_sta *woal_llde_find_sta(struct llde_pkt_sampler *ps,
					   const u8 *sta_addr)
{
	struct llde_sta *e;
	u32 key = woal_llde_mac_key(sta_addr);

	// Coverity violation raised for kernel's API
	// coverity[cert_arr39_c_violation:SUPPRESS]
	// coverity[misra_c_2012_rule_6_1_violation:SUPPRESS]
	hash_for_each_possible (ps->table, e, hnode, key) {
		if (ether_addr_equal(e->sta_addr, sta_addr))
			return e;
	}
	return NULL;
}

/**
 *  @brief This functions seach and create an entry in packet sampler table
 *
 *  @param ps                A pointer to packet sampler
 *  @param sta_addr          A pointer to LLDE potential MAC address
 *
 *  @return                  pointer to llde sta, NULL otherwise
 */
static struct llde_sta *woal_llde_sta_get_create(struct llde_pkt_sampler *ps,
						 const u8 *sta_addr)
{
	struct llde_sta *e;
	u32 key;

	e = woal_llde_find_sta(ps, sta_addr);
	if (e)
		return e;

	e = woal_llde_sta_entry_create(sta_addr);
	if (!e)
		return NULL;

	PRINTM(MMSG, "add sta " MACSTR " to llde\n", MAC2STR(sta_addr));
	key = woal_llde_mac_key(sta_addr);
	// coverity[misra_c_2012_rule_6_1_violation:SUPPRESS]
	hash_add(ps->table, &e->hnode, key);
	return e;
}

/**
 *  @brief This functions update packet count and time for LLDE potential STA
 *
 *  @param ps                A pointer to packet sampler
 *  @param sta_addr          A pointer to LLDE potential MAC address
 *
 *  @return                  N/A
 */
void woal_llde_sta_update_pkt(struct llde_pkt_sampler *ps, const u8 *sta_addr)
{
	struct llde_sta *e;
	unsigned long flags;

	if (!ps || !sta_addr)
		return;

	spin_lock_irqsave(&ps->lock, flags);
	e = woal_llde_sta_get_create(ps, sta_addr);
	if (!e) {
		spin_unlock_irqrestore(&ps->lock, flags);
		return;
	}

	if (!e->feature_enabled)
		e->cur_pkt_count++;

	/* update last_seen to now so active STAs are not evicted */
	e->last_seen_jiffies = jiffies;
	spin_unlock_irqrestore(&ps->lock, flags);
}

/**
 *  @brief This functions deletes sta entry from packet sampler table
 *
 *  @param ps                A pointer to packet sampler
 *  @param sta_addr          A pointer to LLDE potential MAC address
 *
 *  @return                    N/A
 */
void woal_llde_sta_del(struct llde_pkt_sampler *ps, const u8 *sta_addr)
{
	struct llde_sta *e;
	struct hlist_node *tmp;
	u32 key;
	unsigned long flags;

	if (!ps || !sta_addr)
		return;

	spin_lock_irqsave(&ps->lock, flags);
	key = woal_llde_mac_key(sta_addr);
	// Coverity violation raised for kernel's API
	// coverity[cert_arr39_c_violation:SUPPRESS]
	// coverity[misra_c_2012_rule_13_5_violation:SUPPRESS]
	// coverity[misra_c_2012_rule_6_1_violation:SUPPRESS]
	hash_for_each_possible_safe (ps->table, e, tmp, hnode, key) {
		if (ether_addr_equal(e->sta_addr, sta_addr)) {
			PRINTM(MMSG, "llde sta " MACSTR " removed\n",
			       MAC2STR(sta_addr));
			hash_del(&e->hnode);
			spin_unlock_irqrestore(&ps->lock, flags);
			woal_llde_sta_entry_free(e);
			return;
		}
	}
	spin_unlock_irqrestore(&ps->lock, flags);
}

/* per-STA action decided under the lock, executed outside the lock */
struct llde_work_op {
	u8 sta_addr[ETH_ALEN];
	bool do_enable;
	bool do_disable;
};

/**
 *  @brief This functions is an LLDE work to enable/disable LLDE feature
 *
 *  @param work                A pointer to workqueue
 *
 *  @return                    N/A
 */
void woal_llde_work(struct work_struct *work)
{
	struct delayed_work *d_work = to_delayed_work(work);
	struct llde_pkt_sampler *ps =
		// Coverity violation raised for kernel's API
		// coverity[cert_arr39_c_violation:SUPPRESS]
		container_of(d_work, struct llde_pkt_sampler, work);
	struct llde_sta *e;
	struct hlist_node *tmp;
	int bkt;
	unsigned long flags;
	unsigned long now = jiffies;
	unsigned long evict_age_j = 0;
	struct llde_work_op *ops = NULL;
	unsigned int count = 0;
	unsigned int i = 0;

	evict_age_j = msecs_to_jiffies(ps->evict_age_ms ?: AP_PS_EVICT_AGE_MS);

	/*
	 * Phase 1: count how many STA entries currently exist so we can
	 * size the snapshot array. woal_enable_llde() may sleep, so it
	 * cannot be called while holding the spinlock; instead we snapshot
	 * the required actions under the lock and issue commands outside.
	 */
	spin_lock_irqsave(&ps->lock, flags);
	// Coverity violation raised for kernel's API
	// coverity[cert_arr39_c_violation:SUPPRESS]
	// coverity[misra_c_2012_rule_13_5_violation:SUPPRESS]
	// coverity[misra_c_2012_rule_6_1_violation:SUPPRESS]
	// coverity[ATOMICITY:SUPPRESS]
	hash_for_each_safe (ps->table, bkt, tmp, e, hnode)
		count++;
	spin_unlock_irqrestore(&ps->lock, flags);

	if (count == 0)
		goto reschedule;

	ops = kcalloc(count, sizeof(*ops), GFP_KERNEL);
	if (!ops)
		goto reschedule;

	/*
	 * Phase 2: under the lock, decide the action for each STA and copy
	 * the MAC address (by value, not pointer) into the snapshot array.
	 * All reads/writes of e->feature_enabled and e->cur_pkt_count stay
	 * inside the lock to avoid racing with woal_llde_sta_update_pkt().
	 */
	i = 0;
	spin_lock_irqsave(&ps->lock, flags);
	// Coverity violation raised for kernel's API
	// coverity[cert_arr39_c_violation:SUPPRESS]
	// coverity[misra_c_2012_rule_13_5_violation:SUPPRESS]
	// coverity[misra_c_2012_rule_6_1_violation:SUPPRESS]
	// coverity[ATOMICITY:SUPPRESS]
	hash_for_each_safe (ps->table, bkt, tmp, e, hnode) {
		if (i >= count)
			break;

		if (!e->feature_enabled &&
		    e->cur_pkt_count >= ps->enable_threshold) {
			ether_addr_copy(ops[i].sta_addr, e->sta_addr);
			ops[i].do_enable = true;
			i++;
		} else if (e->feature_enabled &&
			   // coverity[misra_c_2012_rule_10_8_violation:SUPPRESS]
			   time_after(now,
				      e->last_seen_jiffies + evict_age_j)) {
			ether_addr_copy(ops[i].sta_addr, e->sta_addr);
			ops[i].do_disable = true;
			i++;
		}
	}
	count = i;
	// spinlock is conditionally released and reacquired within a controlled
	// flow coverity[double_unlock:SUPPRESS]
	spin_unlock_irqrestore(&ps->lock, flags);

	/*
	 * Phase 3: issue firmware commands outside the lock (may sleep),
	 * then re-acquire the lock and update the entry state. The entry may
	 * have been removed while unlocked, so look it up again by MAC and
	 * only touch it if it still exists.
	 */
	for (i = 0; i < count; i++) {
		mlan_status status;
		bool enable = ops[i].do_enable;

		status = woal_enable_llde(ps->priv, ops[i].sta_addr, enable);
		if (status != MLAN_STATUS_SUCCESS)
			continue;

		spin_lock_irqsave(&ps->lock, flags);
		e = woal_llde_find_sta(ps, ops[i].sta_addr);
		if (e) {
			if (ops[i].do_enable) {
				e->feature_enabled = true;
				e->cur_pkt_count = 0;
			} else {
				e->feature_enabled = false;
			}
		}
		spin_unlock_irqrestore(&ps->lock, flags);

		PRINTM(MMSG, "llde %s for sta " MACSTR "\n",
		       enable ? "enabled" : "disabled",
		       MAC2STR(ops[i].sta_addr));
	}

	kfree(ops);

reschedule:
	schedule_delayed_work(&ps->work,
			      woal_ms_to_jiffies_ul(ps->sample_interval_ms ?:
							    AP_PS_SAMPLE_MS));
}

/**
 *  @brief This function stops sampling and disables LLDE for respective STAs
 *
 *  @param ps                A pointer to packet sampler structure
 *
 *  @return                  MLAN_STATUS_SUCCESS or EINVAL otherwise
 */
void woal_llde_start(struct llde_pkt_sampler *ps)
{
	if (!ps) {
		PRINTM(MERROR, "Failed to start llde work\n");
		return;
	}

	schedule_delayed_work(&ps->work,
			      woal_ms_to_jiffies_ul(ps->sample_interval_ms));
}

/**
 *  @brief This function stops sampling and disables LLDE for respective STAs
 *
 *  @param ps                A pointer to packet sampler structure
 *
 *  @return                  N/A
 */
void woal_llde_stop(struct llde_pkt_sampler *ps)
{
	struct llde_sta *e;
	int bkt;
	struct hlist_node *tmp;
	unsigned long flags;

	if (!ps)
		return;

	/*
	 * cancel running or future work and wait for any in-flight
	 * worker to finish
	 */
	cancel_delayed_work_sync(&ps->work);

	spin_lock_irqsave(&ps->lock, flags);
	// Coverity violation raised for kernel's API
	// coverity[cert_arr39_c_violation:SUPPRESS]
	// coverity[misra_c_2012_rule_13_5_violation:SUPPRESS]
	// coverity[misra_c_2012_rule_6_1_violation:SUPPRESS]
	// coverity[ATOMICITY:SUPPRESS]
	hash_for_each_safe (ps->table, bkt, tmp, e, hnode) {
		hash_del(&e->hnode);
		woal_llde_sta_entry_free(e);
	}
	spin_unlock_irqrestore(&ps->lock, flags);

	kfree(ps);
}

/**
 *  @brief This function initializes the packet sampler params
 *
 *  @param priv                A pointer to moal_private structure
 *  @param sample_interval_ms  A pointer to packet sample interval
 *  @param enable_threshold    A pointer to llde enable threshold
 *  @param evict_age_ms        A pointer to sta evict time
 *
 *  @return          sucess:MLAN_STATUS_SUCCESS, MLAN_STATUS_FAILURE otherwise
 */
int woal_llde_init(moal_private *priv)
{
	struct llde_pkt_sampler *ps = priv->llde_sampler;

	if (!ps)
		return -EINVAL;

	memset(ps, 0, sizeof(*ps));
	// Coverity raised warning for kernel API
	// coverity[misra_c_2012_rule_6_1_violation:SUPPRESS]
	hash_init(ps->table);
	// Coverity raised warning for kernel API
	// coverity[useless_call:SUPPRESS]
	spin_lock_init(&ps->lock);
	INIT_DELAYED_WORK(&ps->work, woal_llde_work);

	ps->sample_interval_ms = AP_PS_SAMPLE_MS;
	ps->enable_threshold = AP_PS_ENABLE_THRESH;
	ps->evict_age_ms = AP_PS_EVICT_AGE_MS;
	ps->priv = priv;

	return woal_cfg_llde(ps->priv);
}
