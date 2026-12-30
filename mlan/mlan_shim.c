/** @file mlan_shim.c
 *
 *  @brief This file contains APIs to MOAL module.
 *
 *  Copyright 2008-2021, 2024-2026 NXP
 *
 *  NXP CONFIDENTIAL
 *  The source code contained or described herein and all documents related to
 *  the source code (Materials) are owned by NXP, its
 *  suppliers and/or its licensors. Title to the Materials remains with NXP,
 *  its suppliers and/or its licensors. The Materials contain
 *  trade secrets and proprietary and confidential information of NXP, its
 *  suppliers and/or its licensors. The Materials are protected by worldwide
 *  copyright and trade secret laws and treaty provisions. No part of the
 *  Materials may be used, copied, reproduced, modified, published, uploaded,
 *  posted, transmitted, distributed, or disclosed in any way without NXP's
 *  prior express written permission.
 *
 *  No license under any patent, copyright, trade secret or other intellectual
 *  property right is granted to or conferred upon you by disclosure or delivery
 *  of the Materials, either expressly, by implication, inducement, estoppel or
 *  otherwise. Any license under such intellectual property rights must be
 *  express and approved by NXP in writing.
 *
 *  Alternatively, this software may be distributed under the terms of GPL v2.
 *
 *  SPDX-License-Identifier: GPL-2.0
 *
 *
 */

/**
 *  @mainpage MLAN Driver
 *
 *  @section overview_sec Overview
 *
 *  The MLAN is an OS independent WLAN driver for NXP 802.11
 *  embedded chipset.
 *
 *
 *  Copyright 2008-2021, 2024-2026 NXP
 *
 *  NXP CONFIDENTIAL
 *  The source code contained or described herein and all documents related to
 *  the source code (Materials) are owned by NXP, its
 *  suppliers and/or its licensors. Title to the Materials remains with NXP,
 *  its suppliers and/or its licensors. The Materials contain
 *  trade secrets and proprietary and confidential information of NXP, its
 *  suppliers and/or its licensors. The Materials are protected by worldwide
 *  copyright and trade secret laws and treaty provisions. No part of the
 *  Materials may be used, copied, reproduced, modified, published, uploaded,
 *  posted, transmitted, distributed, or disclosed in any way without NXP's
 *  prior express written permission.
 *
 *  No license under any patent, copyright, trade secret or other intellectual
 *  property right is granted to or conferred upon you by disclosure or delivery
 *  of the Materials, either expressly, by implication, inducement, estoppel or
 *  otherwise. Any license under such intellectual property rights must be
 *  express and approved by NXP in writing.
 *
 */

/********************************************************
 * Change log:
 * 10/13/2008: initial version
 ********************************************************
 */

#include "mlan.h"
#include "mlan_init.h"
#ifdef STA_SUPPORT
#include "mlan_join.h"
#endif
#include "mlan_util.h"
#include "mlan_fw.h"
#include "mlan_main.h"
#include "mlan_wmm.h"
#ifdef SDIO
#include "mlan_sdio.h"
#endif /* SDIO */
#ifdef PCIE
#include "mlan_pcie.h"
#endif /* PCIE */
#ifdef UAP_SUPPORT
#include "mlan_uap.h"
#endif
#include "mlan_11h.h"
#include "mlan_11n_rxreorder.h"

/********************************************************
 * Local Variables
 ********************************************************
 */

/********************************************************
 * Global Variables
 ********************************************************
 */
#ifdef STA_SUPPORT
static mlan_operations mlan_sta_ops = {
	/* init cmd handler */
	wlan_ops_sta_init_cmd,
	/* ioctl handler */
	wlan_ops_sta_ioctl,
	/* cmd handler */
	wlan_ops_sta_prepare_cmd,
	/* cmdresp handler */
	wlan_ops_sta_process_cmdresp,
	/* rx handler */
	wlan_ops_sta_process_rx_packet,
	/* Event handler */
	wlan_ops_sta_process_event,
	/* txpd handler */
	wlan_ops_sta_process_txpd,
	/* BSS role: STA */
	MLAN_BSS_ROLE_STA,
};
#endif
#ifdef UAP_SUPPORT
static mlan_operations mlan_uap_ops = {
	/* init cmd handler */
	wlan_ops_uap_init_cmd,
	/* ioctl handler */
	wlan_ops_uap_ioctl,
	/* cmd handler */
	wlan_ops_uap_prepare_cmd,
	/* cmdresp handler */
	wlan_ops_uap_process_cmdresp,
	/* rx handler */
	wlan_ops_uap_process_rx_packet,
	/* Event handler */
	wlan_ops_uap_process_event,
	/* txpd handler */
	wlan_ops_uap_process_txpd,
	/* BSS role: uAP */
	MLAN_BSS_ROLE_UAP,
};
#endif

/** mlan function table */
mlan_operations *mlan_ops[] = {
#ifdef STA_SUPPORT
	&mlan_sta_ops,
#endif
#ifdef UAP_SUPPORT
	&mlan_uap_ops,
#endif
	MNULL,
};

/** Global moal_assert callback */
t_void (*assert_callback)(t_pvoid pmoal_handle, t_u32 cond) = MNULL;
#ifdef DEBUG_LEVEL1
#ifdef DEBUG_LEVEL2
#define DEFAULT_DEBUG_MASK (0xffffffff)
#else
#define DEFAULT_DEBUG_MASK (MMSG | MFATAL | MERROR)
#endif

/** Global moal_print callback */
t_void (*print_callback)(t_pvoid pmoal_handle, t_u32 level, char *pformat,
			 IN...) = MNULL;

/** Global moal_get_system_time callback */
mlan_status (*get_sys_time_callback)(t_pvoid pmoal_handle, t_pu32 psec,
				     t_pu32 pusec) = MNULL;

/** Global driver debug mit masks */
t_u32 mlan_drvdbg = DEFAULT_DEBUG_MASK;
#endif

#ifdef USB
extern mlan_status wlan_get_usb_device(pmlan_adapter pmadapter);
#endif

static INLINE t_bool wlan_is_adma_supported(mlan_adapter *pmadapter)
{
	t_bool is_adma_supported = 0;
#if defined(PCIE)
	is_adma_supported = IS_PCIE(pmadapter->card_type) &&
			    pmadapter->pcard_pcie->reg->use_adma;
#endif

	return is_adma_supported;
}

/********************************************************
 * Local Functions
 ********************************************************
 */
/**
 *  @brief This function process pending ioctl
 *
 *  @param pmadapter  A pointer to mlan_adapter structure
 *
 */
static void wlan_process_pending_ioctl(mlan_adapter *pmadapter)
{
	pmlan_ioctl_req pioctl_buf;
	mlan_status status = MLAN_STATUS_SUCCESS;
	pmlan_callbacks pcb;
#if defined(STA_SUPPORT) && defined(UAP_SUPPORT)
	pmlan_ds_bss bss = MNULL;
#endif
#ifdef STA_SUPPORT
	pmlan_ds_misc_cfg misc = MNULL;
#endif
	ENTER();

	pcb = &pmadapter->callbacks;

	while ((pioctl_buf = (pmlan_ioctl_req)util_dequeue_list(
			pmadapter->pmoal_handle, &pmadapter->ioctl_pending_q,
			pcb->moal_spin_lock, pcb->moal_spin_unlock))) {
		switch (pioctl_buf->req_id) {
#if defined(STA_SUPPORT) && defined(UAP_SUPPORT)
		case MLAN_IOCTL_BSS:
			bss = (mlan_ds_bss *)pioctl_buf->pbuf;
			if (bss->sub_command == MLAN_OID_BSS_ROLE) {
				PRINTM(MCMND, "Role switch ioctl: %d\n",
				       bss->param.bss_role);
				status = wlan_bss_ioctl_bss_role(pmadapter,
								 pioctl_buf);
			}
			break;
#endif
		case MLAN_IOCTL_MISC_CFG:
			misc = (mlan_ds_misc_cfg *)pioctl_buf->pbuf;
			if (misc->sub_command == MLAN_OID_MISC_WARM_RESET) {
				PRINTM(MCMND, "Warm Reset ioctl\n");
				status = wlan_misc_ioctl_warm_reset(pmadapter,
								    pioctl_buf);
			}
			break;
		default:
			break;
		}
		if (status != MLAN_STATUS_PENDING)
			pcb->moal_ioctl_complete(pmadapter->pmoal_handle,
						 pioctl_buf, status);
	}
	LEAVE();
}

/**
 *  @brief This function checks if all necessary callbacks are set.
 *
 *  @param pmadapter  A pointer to mlan_adapter structure
 *  @param pcb        A pointer to mlan_callbacks structure
 *
 *  @return           MLAN_STATUS_SUCCESS
 *                        All callbacks are set.
 *                    MLAN_STATUS_FAILURE
 *                        Callbacks are missed.
 */
static mlan_status mlan_check_adapter_callbacks(pmlan_adapter pmadapter,
						pmlan_callbacks pcb)
{
	if (!pcb->moal_get_hw_spec_complete || !pcb->moal_init_fw_complete ||
	    !pcb->moal_shutdown_fw_complete ||
	    !pcb->moal_send_packet_complete || !pcb->moal_recv_packet ||
	    !pcb->moal_recv_event || !pcb->moal_ioctl_complete) {
		return MLAN_STATUS_FAILURE;
	}

#if defined(SDIO) || defined(PCIE)
	if (!IS_USB(pmadapter->card_type)) {
		if (!pcb->moal_write_reg || !pcb->moal_read_reg ||
		    !pcb->moal_alloc_mlan_buffer ||
		    !pcb->moal_free_mlan_buffer) {
			return MLAN_STATUS_FAILURE;
		}
	}
#endif

	if (!pcb->moal_get_vdll_data) {
		return MLAN_STATUS_FAILURE;
	}

	if (!pcb->moal_write_data_sync || !pcb->moal_read_data_sync ||
	    !pcb->moal_mfree || !pcb->moal_memcpy || !pcb->moal_memcpy_ext ||
	    !pcb->moal_memcmp || !pcb->moal_get_system_time ||
	    !pcb->moal_init_timer || !pcb->moal_free_timer ||
	    !pcb->moal_get_boot_ktime || !pcb->moal_start_timer ||
	    !pcb->moal_stop_timer || !pcb->moal_init_lock ||
	    !pcb->moal_free_lock || !pcb->moal_spin_lock ||
	    !pcb->moal_spin_unlock || !pcb->moal_hist_data_add ||
	    !pcb->moal_updata_peer_signal || !pcb->moal_do_div) {
		return MLAN_STATUS_FAILURE;
	}

	return MLAN_STATUS_SUCCESS;
}

/********************************************************
 * Global Functions
 ********************************************************
 */

/**
 *  @brief This function registers MOAL to MLAN module.
 *
 *  @param pmdevice        A pointer to a mlan_device structure
 *                         allocated in MOAL
 *  @param ppmlan_adapter  A pointer to a t_void pointer to store
 *                         mlan_adapter structure pointer as the context
 *
 *  @return                MLAN_STATUS_SUCCESS
 *                             The registration succeeded.
 *                         MLAN_STATUS_FAILURE
 *                             The registration failed.
 *
 * mlan_status mlan_register(
 *   pmlan_device     pmdevice,
 *   t_void           **ppmlan_adapter
 * );
 *
 * Comments
 *   MOAL constructs mlan_device data structure to pass moal_handle and
 *   mlan_callback table to MLAN. MLAN returns mlan_adapter pointer to
 *   the ppmlan_adapter buffer provided by MOAL.
 * Headers:
 *   declared in mlan_decl.h
 * See Also
 *   mlan_unregister
 */
mlan_status mlan_register(pmlan_device pmdevice, t_void **ppmlan_adapter)
{
	mlan_status ret = MLAN_STATUS_SUCCESS;
	pmlan_adapter pmadapter = MNULL;
	pmlan_callbacks pcb = MNULL;
	t_u8 i = 0;
	t_u32 j = 0;

	if (!pmdevice || !ppmlan_adapter || !pmdevice->callbacks.moal_print) {
		return MLAN_STATUS_FAILURE;
	}
	MASSERT(ppmlan_adapter);
	MASSERT(pmdevice->callbacks.moal_print);
#ifdef DEBUG_LEVEL1
	print_callback = pmdevice->callbacks.moal_print;
	get_sys_time_callback = pmdevice->callbacks.moal_get_system_time;
#endif
	assert_callback = pmdevice->callbacks.moal_assert;

	ENTER();

	MASSERT(pmdevice->callbacks.moal_malloc);
	MASSERT(pmdevice->callbacks.moal_mfree);
	MASSERT(pmdevice->callbacks.moal_memset);
	MASSERT(pmdevice->callbacks.moal_memmove);
	MASSERT(pmdevice->callbacks.moal_udelay);
	MASSERT(pmdevice->callbacks.moal_usleep_range);

	if (!pmdevice->callbacks.moal_malloc ||
	    !pmdevice->callbacks.moal_mfree ||
	    !pmdevice->callbacks.moal_memset ||
	    !pmdevice->callbacks.moal_memmove ||
	    !pmdevice->callbacks.moal_udelay ||
	    !pmdevice->callbacks.moal_usleep_range) {
		PRINTM(MERROR, "MLAN device callbacks missed\n");
		ret = MLAN_STATUS_FAILURE;
		goto exit_register;
	}
	if (pmdevice->callbacks.moal_recv_amsdu_packet)
		PRINTM(MMSG, "Enable moal_recv_amsdu_packet\n");

	/* Allocate memory for adapter structure */
	if (pmdevice->callbacks.moal_vmalloc && pmdevice->callbacks.moal_vfree)
		ret = pmdevice->callbacks.moal_vmalloc(pmdevice->pmoal_handle,
						       sizeof(mlan_adapter),
						       (t_u8 **)&pmadapter);
	else
		ret = pmdevice->callbacks.moal_malloc(pmdevice->pmoal_handle,
						      sizeof(mlan_adapter),
						      MLAN_MEM_DEF,
						      (t_u8 **)&pmadapter);
	if ((ret != MLAN_STATUS_SUCCESS) || !pmadapter) {
		ret = MLAN_STATUS_FAILURE;
		goto exit_register;
	}

	pmdevice->callbacks.moal_memset(pmdevice->pmoal_handle, pmadapter, 0,
					sizeof(mlan_adapter));

	pcb = &pmadapter->callbacks;

	/* Save callback functions */
	pmdevice->callbacks.moal_memmove(pmadapter->pmoal_handle, pcb,
					 &pmdevice->callbacks,
					 sizeof(mlan_callbacks));

	/* Assertion for all callback functions */
	MASSERT(pcb->moal_get_hw_spec_complete);
	MASSERT(pcb->moal_init_fw_complete);
	MASSERT(pcb->moal_shutdown_fw_complete);
	MASSERT(pcb->moal_send_packet_complete);
	MASSERT(pcb->moal_recv_packet);
	MASSERT(pcb->moal_recv_event);
	MASSERT(pcb->moal_ioctl_complete);
	MASSERT(pcb->moal_get_suspend_state);

#if defined(SDIO) || defined(PCIE)
	if (!IS_USB(pmadapter->card_type)) {
		MASSERT(pcb->moal_write_reg);
		MASSERT(pcb->moal_read_reg);
		MASSERT(pcb->moal_alloc_mlan_buffer);
		MASSERT(pcb->moal_free_mlan_buffer);
	}
#endif
	MASSERT(pcb->moal_get_vdll_data);
	MASSERT(pcb->moal_write_data_sync);
	MASSERT(pcb->moal_read_data_sync);
	MASSERT(pcb->moal_mfree);
	MASSERT(pcb->moal_memcpy);
	MASSERT(pcb->moal_memcpy_ext);
	MASSERT(pcb->moal_memcmp);
	MASSERT(pcb->moal_get_system_time);
	MASSERT(pcb->moal_init_timer);
	MASSERT(pcb->moal_free_timer);
	MASSERT(pcb->moal_get_boot_ktime);
	MASSERT(pcb->moal_start_timer);
	MASSERT(pcb->moal_stop_timer);
	MASSERT(pcb->moal_init_lock);
	MASSERT(pcb->moal_free_lock);
	MASSERT(pcb->moal_spin_lock);
	MASSERT(pcb->moal_spin_unlock);
	MASSERT(pcb->moal_hist_data_add);
	MASSERT(pcb->moal_updata_peer_signal);
	MASSERT(pcb->moal_do_div);

	MASSERT(pcb->moal_get_host_time_ns);
	MASSERT(pcb->moal_unaligned_access.moal_read_u16);
	MASSERT(pcb->moal_unaligned_access.moal_read_u32);
	MASSERT(pcb->moal_unaligned_access.moal_write_u16);
	MASSERT(pcb->moal_unaligned_access.moal_write_u32);

	MASSERT(pcb->moal_random);
	if (mlan_check_adapter_callbacks(pmadapter, pcb) !=
	    MLAN_STATUS_SUCCESS) {
		PRINTM(MERROR, "MLAN adapter callbacks missed\n");
		ret = MLAN_STATUS_FAILURE;
		goto error;
	}

	/* Save pmoal_handle */
	pmadapter->pmoal_handle = pmdevice->pmoal_handle;

	pmadapter->feature_control = pmdevice->feature_control;

	pmadapter->card_type = pmdevice->card_type;
	pmadapter->card_rev = pmdevice->card_rev;
	pmadapter->init_para.uap_max_sta = pmdevice->uap_max_sta;
	pmadapter->init_para.wacp_mode = pmdevice->wacp_mode;
	pmadapter->init_para.fw_data_cfg = pmdevice->fw_data_cfg;
	pmadapter->init_para.mcs32 = pmdevice->mcs32;
	pmadapter->init_para.antcfg = pmdevice->antcfg;
	pmadapter->init_para.reject_addba_req = pmdevice->reject_addba_req;
	pmadapter->init_para.dmcs = pmdevice->dmcs;
	pmadapter->init_para.pref_dbc = pmdevice->pref_dbc;

	pmadapter->init_para.probe_req_rand_sn = pmdevice->probe_req_rand_sn;
	pmadapter->init_para.ibtm = pmdevice->ibtm;

	if (pmadapter->callbacks.moal_memcpy_ext == MNULL) {
		ret = MLAN_STATUS_FAILURE;
		goto error;
	}

#ifdef SDIO
	if (IS_SD(pmadapter->card_type)) {
		PRINTM(MMSG,
		       "Attach mlan adapter operations.card_type is 0x%x.\n",
		       pmdevice->card_type);
		memcpy_ext(pmadapter, &pmadapter->ops, &mlan_sdio_ops,
			   sizeof(mlan_adapter_operations),
			   sizeof(mlan_adapter_operations));
		ret = wlan_get_sdio_device(pmadapter);
		if (ret != MLAN_STATUS_SUCCESS) {
			ret = MLAN_STATUS_FAILURE;
			goto error;
		}
		if ((pmdevice->int_mode == INT_MODE_GPIO) &&
		    (pmdevice->gpio_pin == 0)) {
			PRINTM(MINFO,
			       "SDIO_GPIO_INT_CONFIG: FW will duplicate SDIO Intr on GPIO-21\n");
		}
		pmadapter->init_para.int_mode = pmdevice->int_mode;
		pmadapter->init_para.gpio_pin = pmdevice->gpio_pin;
		/* card specific probing has been deferred until now .. */
		ret = wlan_sdio_probe(pmadapter);
		if (ret != MLAN_STATUS_SUCCESS) {
			ret = MLAN_STATUS_FAILURE;
			goto error;
		}
		pmadapter->pcard_sd->max_blk_count = pmdevice->max_blk_count;
		pmadapter->pcard_sd->sdio_blk_size = pmdevice->sdio_blk_size;
		pmadapter->pcard_sd->spi_mode = pmdevice->spi_mode;
		pmadapter->pcard_sd->max_segs = pmdevice->max_segs;
		pmadapter->pcard_sd->max_seg_size = pmdevice->max_seg_size;

		pmadapter->init_para.mpa_tx_cfg = pmdevice->mpa_tx_cfg;
		pmadapter->init_para.mpa_rx_cfg = pmdevice->mpa_rx_cfg;
		pmadapter->pcard_sd->sdio_rx_aggr_enable =
			pmdevice->sdio_rx_aggr_enable;
		pmadapter->init_para.sdio_pd = pmdevice->sdio_pd;
		pmadapter->init_para.partial_io = pmdevice->partial_io;
	}
#endif

	/* By default BA timeout is supported unless FW reports it as not
	 * supported in multi-client capabilites	 */
	pmadapter->tx_ba_timeout_support = 1;

#ifdef PCIE
	if (IS_PCIE(pmadapter->card_type)) {
		MASSERT(pcb->moal_malloc_consistent);
		MASSERT(pcb->moal_mfree_consistent);
		MASSERT(pcb->moal_map_memory);
		MASSERT(pcb->moal_unmap_memory);
		if (!pcb->moal_malloc_consistent ||
		    !pcb->moal_mfree_consistent || !pcb->moal_map_memory ||
		    !pcb->moal_unmap_memory) {
			PRINTM(MERROR, "MLAN PCIE callback missed\n");
			ret = MLAN_STATUS_FAILURE;
			goto error;
		}
		PRINTM(MMSG,
		       "Attach mlan adapter operations.card_type is 0x%x.\n",
		       pmdevice->card_type);
		/* coverity assumes that Passing pmadapter to memset,
		 *  sets pmadapter->callbacks.moal_memcpy_ext to NULL
		 */
		memcpy_ext(pmadapter, &pmadapter->ops, &mlan_pcie_ops,
			   sizeof(mlan_adapter_operations),
			   sizeof(mlan_adapter_operations));
		pmadapter->init_para.ring_size = pmdevice->ring_size;
		pmadapter->init_para.max_tx_pending = pmdevice->max_tx_pending;
		pmadapter->init_para.tx_budget = pmdevice->tx_budget;
		pmadapter->init_para.mclient_scheduling =
			pmdevice->mclient_scheduling;

		ret = wlan_get_pcie_device(pmadapter);
		if (ret != MLAN_STATUS_SUCCESS) {
			ret = MLAN_STATUS_FAILURE;
			goto error;
		}

		pmadapter->init_para.copy_on_rx =
			pmdevice->copy_on_rx &&
			wlan_is_adma_supported(pmadapter);
		pmadapter->init_para.copy_on_tx =
			pmdevice->copy_on_tx &&
			wlan_is_adma_supported(pmadapter);
	}
#endif

#ifdef USB
	if (IS_USB(pmadapter->card_type)) {
		MASSERT(pcb->moal_write_data_async);
		MASSERT(pcb->moal_recv_complete);
		if (!pcb->moal_write_data_async || !pcb->moal_recv_complete) {
			PRINTM(MERROR, "MLAN USB callback missed\n");
			ret = MLAN_STATUS_FAILURE;
			goto error;
		}
		PRINTM(MMSG,
		       "Attach mlan adapter operations.card_type is 0x%x.\n",
		       pmdevice->card_type);
		/* coverity assumes that Passing pmadapter to memset,
		 * sets pmadapter->callbacks.moal_memcpy_ext to NULL but
		 * memset of pmadapter will not nullify
		 * pmadapter->callbacks.moal_memcpy_ext.
		 */
		memcpy_ext(pmadapter, &pmadapter->ops, &mlan_usb_ops,
			   sizeof(mlan_adapter_operations),
			   sizeof(mlan_adapter_operations));
		ret = wlan_get_usb_device(pmadapter);
		if (ret != MLAN_STATUS_SUCCESS) {
			ret = MLAN_STATUS_FAILURE;
			goto error;
		}
	}
#endif

#ifdef DEBUG_LEVEL1
	mlan_drvdbg = pmdevice->drvdbg;
#endif

#ifdef MFG_CMD_SUPPORT
	pmadapter->init_para.mfg_mode = pmdevice->mfg_mode;
#endif
	pmadapter->init_para.auto_ds = pmdevice->auto_ds;
	pmadapter->init_para.ext_scan = pmdevice->ext_scan;
	pmadapter->init_para.bootup_cal_ctrl = pmdevice->bootup_cal_ctrl;
	pmadapter->init_para.ps_mode = pmdevice->ps_mode;
	if (pmdevice->max_tx_buf == MLAN_TX_DATA_BUF_SIZE_2K ||
	    pmdevice->max_tx_buf == MLAN_TX_DATA_BUF_SIZE_4K ||
	    pmdevice->max_tx_buf == MLAN_TX_DATA_BUF_SIZE_12K ||
	    pmdevice->max_tx_buf == MLAN_TX_DATA_BUF_SIZE_8K)
		pmadapter->init_para.max_tx_buf = pmdevice->max_tx_buf;
#ifdef STA_SUPPORT
	pmadapter->init_para.cfg_11d = pmdevice->cfg_11d;
#else
	pmadapter->init_para.cfg_11d = 0;
#endif
	if (IS_DFS_SUPPORT(pmadapter->feature_control))
		pmadapter->init_para.dfs_master_radar_det_en =
			DFS_MASTER_RADAR_DETECT_EN;
	pmadapter->init_para.dfs_slave_radar_det_en = DFS_SLAVE_RADAR_DETECT_EN;
	pmadapter->init_para.dev_cap_mask = pmdevice->dev_cap_mask;
	pmadapter->init_para.indrstcfg = pmdevice->indrstcfg;
	pmadapter->rx_work_flag = pmdevice->rx_work;
	pmadapter->init_para.passive_to_active_scan =
		pmdevice->passive_to_active_scan;
	pmadapter->fixed_beacon_buffer = pmdevice->fixed_beacon_buffer;

	pmadapter->multiple_dtim = pmdevice->multi_dtim;
	pmadapter->inact_tmo = pmdevice->inact_tmo;
	pmadapter->init_para.drcs_chantime_mode = pmdevice->drcs_chantime_mode;
	pmadapter->second_mac = pmdevice->second_mac;
	pmadapter->napi = pmdevice->napi;
	pmadapter->hs_wake_interval = pmdevice->hs_wake_interval;
	if (pmdevice->indication_gpio != 0xff) {
		pmadapter->ind_gpio = pmdevice->indication_gpio & 0x0f;
		pmadapter->level = (pmdevice->indication_gpio & 0xf0) >> 4;
		if (pmadapter->level != 0 && pmadapter->level != 1) {
			PRINTM(MERROR,
			       "Indication GPIO level is wrong and will use default value 0.\n");
			pmadapter->level = 0;
		}
	}
	pmadapter->hs_mimo_switch = pmdevice->hs_mimo_switch;
#ifdef USB
	if (IS_USB(pmadapter->card_type)) {
		pmadapter->tx_cmd_ep = pmdevice->tx_cmd_ep;
		pmadapter->rx_cmd_ep = pmdevice->rx_cmd_ep;
		pmadapter->tx_data_ep = pmdevice->tx_data_ep;
		pmadapter->rx_data_ep = pmdevice->rx_data_ep;
		pmadapter->usb_tx_ports[0] = pmdevice->tx_data_ep;
		pmadapter->usb_tx_ports[1] = pmdevice->tx_data2_ep;
	}
#endif
	pmadapter->init_para.dfs53cfg = pmdevice->dfs53cfg;
	pmadapter->init_para.dfs_offload = pmdevice->dfs_offload;
	pmadapter->init_para.disable_11h_tpc = pmdevice->disable_11h_tpc;
	pmadapter->init_para.tpe_ie_ignore = pmdevice->tpe_ie_ignore;
	pmadapter->init_para.amsdu_disable = pmdevice->amsdu_disable;
	pmadapter->init_para.amsdu_rx_size = pmdevice->amsdu_rx_size;
	pmadapter->priv_num = 0;
	pmadapter->priv[0] = MNULL;

	if (pcb->moal_vmalloc && pcb->moal_vfree)
		ret = pcb->moal_vmalloc(pmadapter->pmoal_handle,
					sizeof(mlan_private),
					(t_u8 **)&pmadapter->priv[0]);
	else
		ret = pcb->moal_malloc(pmadapter->pmoal_handle,
				       sizeof(mlan_private), MLAN_MEM_DEF,
				       (t_u8 **)&pmadapter->priv[0]);
	if (ret != MLAN_STATUS_SUCCESS || !pmadapter->priv[0]) {
		ret = MLAN_STATUS_FAILURE;
		goto error;
	}

	pmadapter->priv_num++;
	// memset of pmadapter->priv[0] will not nullify pmadapter->pcard_pcie
	//  coverity[overwrite_var:SUPPRESS]
	memset(pmadapter, pmadapter->priv[0], 0, sizeof(mlan_private));

	pmadapter->priv[0]->adapter = pmadapter;
	if (pmdevice->drv_mode & DRV_MODE_MASK) {
		/* Save bss_type, frame_type & bss_priority */
		pmadapter->priv[0]->bss_type = 0xff;
		pmadapter->priv[0]->frame_type = MLAN_DATA_FRAME_TYPE_ETH_II;
		pmadapter->priv[0]->bss_priority = 0;
		pmadapter->priv[0]->bss_role = MLAN_BSS_ROLE_STA;

		/* Save bss_index and bss_num */
		pmadapter->priv[0]->bss_index = 0;
		pmadapter->priv[0]->bss_num = 0xff;
	} else {
		pmadapter->priv[0]->bss_type =
			(t_u8)pmdevice->bss_attr[0].bss_type;
		pmadapter->priv[0]->frame_type =
			(t_u8)pmdevice->bss_attr[0].frame_type;
		pmadapter->priv[0]->bss_priority =
			(t_u8)pmdevice->bss_attr[0].bss_priority;
		if (pmdevice->bss_attr[0].bss_type == MLAN_BSS_TYPE_STA)
			pmadapter->priv[0]->bss_role = MLAN_BSS_ROLE_STA;
		else if (pmdevice->bss_attr[0].bss_type == MLAN_BSS_TYPE_UAP)
			pmadapter->priv[0]->bss_role = MLAN_BSS_ROLE_UAP;
#ifdef WIFI_DIRECT_SUPPORT
		else if (pmdevice->bss_attr[0].bss_type ==
			 MLAN_BSS_TYPE_WIFIDIRECT) {
			pmadapter->priv[0]->bss_role = MLAN_BSS_ROLE_STA;
			if (pmdevice->bss_attr[0].bss_virtual)
				pmadapter->priv[0]->bss_virtual = MTRUE;
		}
#endif
		/* Save bss_index and bss_num */
		pmadapter->priv[0]->bss_index = 0;
		pmadapter->priv[0]->bss_num =
			(t_u8)pmdevice->bss_attr[0].bss_num;
	}

#ifdef SECURE_HOST
	pmadapter->shc_secure_host = pmdevice->secure_host;
	if (pmadapter->shc_secure_host && pmadapter->second_mac) {
		if (pcb->moal_secure_host_derive_traffic_keys(
			    pmadapter->pmoal_handle) ||
		    pcb->moal_secure_host_data_ctx_init(
			    pmadapter->pmoal_handle)) {
			goto error;
		}
	}
#endif

	/* init function table */
	for (j = 0; mlan_ops[j]; j++) {
		if (mlan_ops[j]->bss_role == GET_BSS_ROLE(pmadapter->priv[0])) {
			// memset of pmadapter->priv[0] will not nullify
			// pmadapter->callbacks.moal_memcpy_ext
			// coverity[cert_exp34_c_violation:SUPPRESS]
			memcpy_ext(pmadapter, &pmadapter->priv[0]->ops,
				   mlan_ops[j], sizeof(mlan_operations),
				   sizeof(mlan_operations));
			break;
		}
	}
	/** back up bss_attr table */
	// memset of pmadapter->priv[0] will not nullify
	// pmadapter->callbacks.moal_memcpy_ext
	// coverity[cert_exp34_c_violation:SUPPRESS]
	memcpy_ext(pmadapter, pmadapter->bss_attr, pmdevice->bss_attr,
		   sizeof(pmadapter->bss_attr), sizeof(pmadapter->bss_attr));

	/* Initialize lock variables */
	if (wlan_init_lock_list(pmadapter) != MLAN_STATUS_SUCCESS) {
		ret = MLAN_STATUS_FAILURE;
		goto error;
	}

	/** init lock varible for first priv */
	if (wlan_init_priv_lock_list(pmadapter, 0) != MLAN_STATUS_SUCCESS) {
		ret = MLAN_STATUS_FAILURE;
		goto error;
	}

	/* Allocate memory for member of adapter structure */
	if (wlan_allocate_adapter(pmadapter)) {
		ret = MLAN_STATUS_FAILURE;
		goto error;
	}

	/* Initialize timers */
	if (wlan_init_timer(pmadapter) != MLAN_STATUS_SUCCESS) {
		ret = MLAN_STATUS_FAILURE;
		goto error;
	}
	pmadapter->driver_status = MFALSE;
	/* Return pointer of mlan_adapter to MOAL */
	*ppmlan_adapter = pmadapter;

	goto exit_register;

error:
	PRINTM(MINFO, "Leave mlan_register with error\n");
	/* Free adapter structure */
	wlan_free_adapter(pmadapter);

	for (i = 0; i < MLAN_MAX_BSS_NUM; i++) {
		if (pmadapter->priv[i]) {
			if (pcb->moal_vmalloc && pcb->moal_vfree)
				pcb->moal_vfree(pmadapter->pmoal_handle,
						(t_u8 *)pmadapter->priv[i]);
			else if (pcb->moal_mfree)
				pcb->moal_mfree(pmadapter->pmoal_handle,
						(t_u8 *)pmadapter->priv[i]);
		}
	}
	if (pcb->moal_vmalloc && pcb->moal_vfree)
		pcb->moal_vfree(pmadapter->pmoal_handle, (t_u8 *)pmadapter);
	else if (pcb->moal_mfree)
		pcb->moal_mfree(pmadapter->pmoal_handle, (t_u8 *)pmadapter);

exit_register:
	LEAVE();
	return ret;
}

/**
 *  @brief This function unregisters MOAL from MLAN module.
 *
 *  @param padapter  A pointer to a mlan_device structure
 *                         allocated in MOAL
 *
 *  @return                MLAN_STATUS_SUCCESS
 *                             The deregistration succeeded.
 */
mlan_status mlan_unregister(t_void *padapter)
{
	mlan_status ret = MLAN_STATUS_SUCCESS;
	mlan_adapter *pmadapter = (mlan_adapter *)padapter;
	pmlan_callbacks pcb;
	t_s32 i = 0;

	MASSERT(padapter);
	if (!padapter) {
		PRINTM(MERROR, "%s: null adpater pointer\n", __FUNCTION__);
		return MLAN_STATUS_FAILURE;
	}

	ENTER();

	pcb = &pmadapter->callbacks;

	/* Free adapter structure */
	wlan_free_adapter(pmadapter);

	/* Free private structures */
	for (i = 0; i < pmadapter->priv_num; i++) {
		if (pmadapter->priv[i]) {
			if (pcb->moal_vmalloc && pcb->moal_vfree)
				pcb->moal_vfree(pmadapter->pmoal_handle,
						(t_u8 *)pmadapter->priv[i]);
			else if (pcb->moal_mfree)
				pcb->moal_mfree(pmadapter->pmoal_handle,
						(t_u8 *)pmadapter->priv[i]);
		}
	}

	/* Free mlan_adapter */
	if (pcb->moal_vmalloc && pcb->moal_vfree)
		pcb->moal_vfree(pmadapter->pmoal_handle, (t_u8 *)pmadapter);
	else if (pcb->moal_mfree)
		pcb->moal_mfree(pmadapter->pmoal_handle, (t_u8 *)pmadapter);

	LEAVE();
	return ret;
}

/**
 *  @brief This function reads metadata support enabled firmware
 *
 *  @param padapter   A pointer mlan_adapter structure
 *  @param pmfw       A pointer to firmware image
 *
 *  @return           MLAN_STATUS_SUCCESS - successful parse or if no meta data
 *                    MLAN_STATUS_FAILURE - failure to parse metadata
 */
mlan_status mlan_read_meta_data(mlan_adapter *pmadapter, pmlan_fw_image pmfw)
{
	mlan_status ret = MLAN_STATUS_FAILURE;
	t_u8 magic[META_MAGIC_LEN] = {0x6d, 0x65, 0x74, 0x61,
				      0x6d, 0x61, 0x67, 0x63};
	t_u32 len = 0, offset = 0;
	const t_u8 *meta_payload = MNULL;
	const FWMetaData *data;
	const FWHeader *header;
	t_u32 fw_data_crc;
	t_u32 hdr_crc, local_data_crc;
	pmlan_callbacks pcb = &pmadapter->callbacks;

	if (pmfw->fw_len < (MIN_PAYLOAD_LEN + sizeof(FWHeader))) {
		PRINTM(MERROR,
		       "FW length too short (%d bytes) to parse meta data\n",
		       pmfw->fw_len);
		return ret;
	}

	/** check for metamagic in firmware */
	if (memcmp(pmadapter, magic,
		   (pmfw->pfw_buf + pmfw->fw_len) - META_MAGIC_OFFSET,
		   META_MAGIC_LEN)) {
#ifdef SECURE_HOST
		if (pmadapter->shc_secure_host)
			PRINTM(MERROR,
			       "Secure host failed: No Meta magic in FW\n");
		else
#endif
			ret = MLAN_STATUS_SUCCESS;

		LEAVE();
		return ret;
	}

	/** read length */
	memcpy_ext(pmadapter, &len,
		   (pmfw->pfw_buf + pmfw->fw_len) - DATA_CRC_OFFSET -
			   META_MAGIC_OFFSET,
		   sizeof(len), sizeof(len));

	if (len < MIN_PAYLOAD_LEN) {
		PRINTM(MMSG, "Invalid meta data len 0x%x in fw image\n", len);
		LEAVE();
		return ret;
	}

	/* len is read from the (untrusted) FW image. Upper-bound it so the
	 * header/meta_payload pointers computed below stay within the buffer
	 * and the CRC walks do not read wildly before/after it.
	 */
	if (len + sizeof(FWHeader) > pmfw->fw_len) {
		PRINTM(MERROR, "Meta data len 0x%x exceeds fw image len 0x%x\n",
		       len, pmfw->fw_len);
		LEAVE();
		return ret;
	}

	/** check if metadata starts with command 24 */
	header = (const FWHeader *)((pmfw->pfw_buf + pmfw->fw_len) -
				    (len + sizeof(FWHeader)));
	if (wlan_le32_to_cpu(header->dnld_cmd) != FW_CMD_24) {
		PRINTM(MERROR, "Invalid command id:0x%x\n", header->dnld_cmd);
		LEAVE();
		return ret;
	}

	memcpy_ext(pmadapter, &fw_data_crc,
		   (pmfw->pfw_buf + pmfw->fw_len) - DATA_CRC_OFFSET,
		   DATA_CRC_LEN, DATA_CRC_LEN);

	meta_payload = (pmfw->pfw_buf + pmfw->fw_len) - len;

	hdr_crc = pcb->moal_crc32_be(0, (const t_u8 *)header,
				     sizeof(FWHeader) - 4);
	local_data_crc = pcb->moal_crc32_be(0, meta_payload, len - 4);

	/* compare header crc from firmware and locally generated header crc */
	if (hdr_crc != header->crc) {
		PRINTM(MERROR, "Invalid header crc\n");
		LEAVE();
		return ret;
	}

	/* compare data crc from firmware and locally generated data crc */
	if (local_data_crc != fw_data_crc) {
		PRINTM(MERROR, "Invalid data crc\n");
		LEAVE();
		return ret;
	}

	/* parse metadata for mandatory fields for Wi-Fi */
	while (offset + sizeof(FWMetaData) <= len) {
		data = (const FWMetaData *)(meta_payload + offset);
		if (data->flag == TLV_FLAG_WIFI) {
			if (data->id == TLV_ID_UUID) {
				offset += sizeof(FWMetaData);
				memcpy_ext(
					pmadapter, pmadapter->uuid,
					(const t_u8 *)(meta_payload + offset),
					TLV_ID_UUID_LEN, TLV_ID_UUID_LEN);
				offset += data->len;
			} else if (data->id == TLV_ID_PUBLIC_KEY) {
				/**
				 * Increment by "1" since public key prefixed
				 * with 0x4 to indicate uncompressed public key
				 * which forces firmware metadata to be padded
				 * with "3" bytes for alignment.
				 */
				offset += sizeof(FWMetaData) + 1;
				memcpy_ext(
					pmadapter, pmadapter->key,
					(const t_u8 *)(meta_payload + offset),
					TLV_ID_PUBLIC_KEY_LEN,
					TLV_ID_PUBLIC_KEY_LEN);
				offset += data->len + 3;
				pmadapter->fw_meta_data_len =
					len + sizeof(FWHeader);
				break;
			}
		} else {
			offset += sizeof(FWMetaData) + data->len;
			if (data->id == TLV_ID_PUBLIC_KEY)
				offset += 3;
		}
	}

	return MLAN_STATUS_SUCCESS;
}

/**
 *  @brief This function downloads the firmware
 *
 *  @param padapter   A pointer to a t_void pointer to store
 *                         mlan_adapter structure pointer
 *  @param pmfw            A pointer to firmware image
 *
 *  @return                MLAN_STATUS_SUCCESS
 *                             The firmware download succeeded.
 *                         MLAN_STATUS_FAILURE
 *                             The firmware download failed.
 */
mlan_status mlan_dnld_fw(t_void *padapter, pmlan_fw_image pmfw)
{
	mlan_status ret = MLAN_STATUS_FAILURE;
	mlan_adapter *pmadapter = (mlan_adapter *)padapter;

	ENTER();
	MASSERT(padapter);
	if (!padapter) {
		PRINTM(MERROR, "%s: null adpater pointer\n", __FUNCTION__);
		LEAVE();
		return MLAN_STATUS_FAILURE;
	}

	if (!pmadapter->second_mac)
		if (mlan_read_meta_data(pmadapter, pmfw) != MLAN_STATUS_SUCCESS)
			return ret;

	/* Download helper/firmware */
	if (pmfw) {
		ret = pmadapter->ops.dnld_fw(pmadapter, pmfw);
		if (ret != MLAN_STATUS_SUCCESS) {
			PRINTM(MERROR, "wlan_dnld_fw fail ret=0x%x\n", ret);
			LEAVE();
			return ret;
		}
	}

	LEAVE();
	return ret;
}

/**
 *  @brief This function mask host interrupt from firmware
 *
 *  @param padapter   A pointer to a t_void pointer to store
 *                         mlan_adapter structure pointer
 *
 *  @return                MLAN_STATUS_SUCCESS
 *                             The firmware download succeeded.
 *                         MLAN_STATUS_FAILURE
 *                             The firmware download failed.
 */
mlan_status mlan_disable_host_int(t_void *padapter)
{
	mlan_status ret = MLAN_STATUS_FAILURE;
	mlan_adapter *pmadapter = (mlan_adapter *)padapter;

	ENTER();
	MASSERT(padapter);
	if (!padapter) {
		PRINTM(MERROR, "%s: null adpater pointer\n", __FUNCTION__);
		LEAVE();
		return MLAN_STATUS_FAILURE;
	}

	/* mask host interrupt from firmware */
	if (pmadapter->ops.disable_host_int) {
		ret = pmadapter->ops.disable_host_int(pmadapter);
		if (ret != MLAN_STATUS_SUCCESS) {
			PRINTM(MERROR,
			       "mlan_disable_host_int fail ret = 0x%x\n", ret);
			LEAVE();
			return ret;
		}
	}

	LEAVE();
	return ret;
}

/**
 *  @brief This function unmask host interrupt from firmware
 *
 *  @param padapter   A pointer to a t_void pointer to store
 *                         mlan_adapter structure pointer
 *
 *  @return                MLAN_STATUS_SUCCESS
 *                             The firmware download succeeded.
 *                         MLAN_STATUS_FAILURE
 *                             The firmware download failed.
 */
mlan_status mlan_enable_host_int(t_void *padapter)
{
	mlan_status ret = MLAN_STATUS_FAILURE;
	mlan_adapter *pmadapter = (mlan_adapter *)padapter;

	ENTER();
	MASSERT(padapter);
	if (!padapter) {
		PRINTM(MERROR, "%s: null adpater pointer\n", __FUNCTION__);
		LEAVE();
		return MLAN_STATUS_FAILURE;
	}

	/* unmask host interrupt from firmware */
	if (pmadapter->ops.enable_host_int) {
		ret = pmadapter->ops.enable_host_int(pmadapter);
		if (ret != MLAN_STATUS_SUCCESS) {
			PRINTM(MERROR, "mlan_enable_host_int fail ret = 0x%x\n",
			       ret);
			LEAVE();
			return ret;
		}
	}

	LEAVE();
	return ret;
}

/**
 *  @brief This function pass init param to MLAN
 *
 *  @param padapter  A pointer to a t_void pointer to store
 *                        mlan_adapter structure pointer
 *  @param pparam         A pointer to mlan_init_param structure
 *
 *  @return               MLAN_STATUS_SUCCESS
 *
 */
mlan_status mlan_set_init_param(t_void *padapter, pmlan_init_param pparam)
{
	mlan_status ret = MLAN_STATUS_SUCCESS;
	mlan_adapter *pmadapter = (mlan_adapter *)padapter;

	ENTER();
	MASSERT(padapter);
	if (!padapter) {
		PRINTM(MERROR, "%s: null adpater pointer\n", __FUNCTION__);
		LEAVE();
		return MLAN_STATUS_FAILURE;
	}

	/** Save DPD data in MLAN */
	if ((pparam->pdpd_data_buf) || (pparam->dpd_data_len > 0)) {
		pmadapter->pdpd_data = pparam->pdpd_data_buf;
		pmadapter->dpd_data_len = pparam->dpd_data_len;
	}
	if (pparam->ptxpwr_data_buf && (pparam->txpwr_data_len > 0)) {
		pmadapter->ptxpwr_data = pparam->ptxpwr_data_buf;
		pmadapter->txpwr_data_len = pparam->txpwr_data_len;
	}
	/** Save cal data in MLAN */
	if ((pparam->pcal_data_buf) && (pparam->cal_data_len > 0)) {
		pmadapter->pcal_data = pparam->pcal_data_buf;
		pmadapter->cal_data_len = pparam->cal_data_len;
	}

	LEAVE();
	return ret;
}

/**
 *  @brief This function initializes the firmware
 *
 *  @param padapter   A pointer to a t_void pointer to store
 *                         mlan_adapter structure pointer
 *
 *  @return                MLAN_STATUS_SUCCESS
 *                             The firmware initialization succeeded.
 *                         MLAN_STATUS_PENDING
 *                             The firmware initialization is pending.
 *                         MLAN_STATUS_FAILURE
 *                             The firmware initialization failed.
 */
mlan_status mlan_init_fw(t_void *padapter)
{
	mlan_status ret = MLAN_STATUS_SUCCESS;
	mlan_adapter *pmadapter = (mlan_adapter *)padapter;

	ENTER();
	MASSERT(padapter);
	if (!padapter) {
		PRINTM(MERROR, "%s: null adpater pointer\n", __FUNCTION__);
		LEAVE();
		return MLAN_STATUS_FAILURE;
	}

	pmadapter->hw_status = WlanHardwareStatusGetHwSpec;

	/* Initialize firmware, may return PENDING */
	ret = wlan_init_fw(pmadapter);
	PRINTM(MINFO, "wlan_init_fw returned ret=0x%x\n", ret);

	LEAVE();
	return ret;
}

/**
 *  @brief Shutdown firmware
 *
 *  @param padapter    A pointer to mlan_adapter structure
 *
 *  @return     MLAN_STATUS_SUCCESS
 *                              The firmware shutdown call succeeded.
 *              MLAN_STATUS_PENDING
 *                              The firmware shutdown call is pending.
 *              MLAN_STATUS_FAILURE
 *                              The firmware shutdown call failed.
 */
mlan_status mlan_shutdown_fw(t_void *padapter)
{
	mlan_status ret = MLAN_STATUS_PENDING;
	mlan_adapter *pmadapter = (mlan_adapter *)padapter;
	pmlan_buffer pmbuf;
	pmlan_ioctl_req pioctl_buf;
	pmlan_callbacks pcb;
	t_s32 i = 0;

	ENTER();

	MASSERT(padapter);
	if (!padapter) {
		PRINTM(MERROR, "%s: null adpater pointer\n", __FUNCTION__);
		LEAVE();
		return MLAN_STATUS_FAILURE;
	}

	/* MLAN already shutdown */
	if (pmadapter->hw_status == WlanHardwareStatusNotReady) {
		LEAVE();
		return MLAN_STATUS_SUCCESS;
	}

	pmadapter->hw_status = WlanHardwareStatusClosing;
	/* Wait for mlan_process to complete */
	if (pmadapter->mlan_processing) {
		PRINTM(MWARN, "MLAN main processing is still running\n");
		LEAVE();
		return ret;
	}

	/* Shut down MLAN */
	PRINTM(MINFO, "Shutdown MLAN...\n");

	/* Cancel all pending commands and complete ioctls */
	wlan_cancel_all_pending_cmd(pmadapter, MTRUE);

	/* Clean up priv structures */
	for (i = 0; i < pmadapter->priv_num; i++) {
		if (pmadapter->priv[i])
			wlan_free_priv(pmadapter->priv[i]);
	}

	pcb = &pmadapter->callbacks;
	/** cancel pending ioctl */
	while ((pioctl_buf = (pmlan_ioctl_req)util_dequeue_list(
			pmadapter->pmoal_handle, &pmadapter->ioctl_pending_q,
			pcb->moal_spin_lock, pcb->moal_spin_unlock))) {
		pioctl_buf->status_code = MLAN_ERROR_CMD_CANCEL;
		pcb->moal_ioctl_complete(pmadapter->pmoal_handle, pioctl_buf,
					 MLAN_STATUS_FAILURE);
	}

	while ((pmbuf = (pmlan_buffer)util_dequeue_list(
			pmadapter->pmoal_handle, &pmadapter->rx_data_queue,
			pcb->moal_spin_lock, pcb->moal_spin_unlock))) {
#ifdef USB
		if (IS_USB(pmadapter->card_type))
			pcb->moal_recv_complete(pmadapter->pmoal_handle, pmbuf,
						pmadapter->rx_data_ep,
						MLAN_STATUS_FAILURE);
#endif
#if defined(SDIO) || defined(PCIE)
		if (!IS_USB(pmadapter->card_type))
			wlan_free_mlan_buffer(pmadapter, pmbuf);
#endif
	}
	pmadapter->rx_pkts_queued = 0;
#ifdef PCIE
	if (IS_PCIE(pmadapter->card_type) &&
	    wlan_set_drv_ready_reg(pmadapter, 0)) {
		PRINTM(MERROR, "Failed to write driver not-ready signature\n");
	}
#endif

	/* Notify completion */
	ret = wlan_shutdown_fw_complete(pmadapter);

	LEAVE();
	return ret;
}

/**
 *  @brief queue main work
 *
 *  @param pmadapter	A pointer to mlan_adapter structure
 *
 *  @return			N/A
 */
static t_void mlan_queue_main_work(mlan_adapter *pmadapter)
{
	pmlan_callbacks pcb = &pmadapter->callbacks;

	ENTER();
	pcb->moal_spin_lock(pmadapter->pmoal_handle,
			    pmadapter->pmain_proc_lock);

	/* Check if already processing */
	if (pmadapter->mlan_processing) {
		pmadapter->more_task_flag = MTRUE;
		pcb->moal_spin_unlock(pmadapter->pmoal_handle,
				      pmadapter->pmain_proc_lock);
	} else {
		pcb->moal_spin_unlock(pmadapter->pmoal_handle,
				      pmadapter->pmain_proc_lock);
		wlan_recv_event(wlan_get_priv(pmadapter, MLAN_BSS_ROLE_ANY),
				DEFAULT_LINK_IDX,
				MLAN_EVENT_ID_DRV_DEFER_HANDLING, MNULL);
	}
	LEAVE();
	return;
}

/**
 *  @brief queue rx_work
 *
 *  @param pmadapter	A pointer to mlan_adapter structure
 *
 *  @return			N/A
 */
static t_void mlan_queue_rx_work(mlan_adapter *pmadapter)
{
	pmlan_callbacks pcb = &pmadapter->callbacks;

	ENTER();

	pcb->moal_spin_lock(pmadapter->pmoal_handle, pmadapter->prx_proc_lock);

	/* Check if already processing */
	if (pmadapter->mlan_rx_processing) {
		pmadapter->more_rx_task_flag = MTRUE;
		pcb->moal_spin_unlock(pmadapter->pmoal_handle,
				      pmadapter->prx_proc_lock);
	} else {
		pcb->moal_spin_unlock(pmadapter->pmoal_handle,
				      pmadapter->prx_proc_lock);
		wlan_recv_event(wlan_get_priv(pmadapter, MLAN_BSS_ROLE_ANY),
				DEFAULT_LINK_IDX,
				MLAN_EVENT_ID_DRV_DEFER_RX_WORK, MNULL);
	}
	LEAVE();
	return;
}

/**
 *  @brief block main process
 *
 *  @param pmadapter	A pointer to mlan_adapter structure
 *  @param block            MTRUE/MFALSE
 *
 *  @return			N/A
 */
void mlan_block_main_process(mlan_adapter *pmadapter, t_u8 block)
{
	pmlan_callbacks pcb = &pmadapter->callbacks;

	pcb->moal_spin_lock(pmadapter->pmoal_handle,
			    pmadapter->pmain_proc_lock);
	if (!block) {
		pmadapter->main_lock_flag = MFALSE;
		pcb->moal_spin_unlock(pmadapter->pmoal_handle,
				      pmadapter->pmain_proc_lock);
	} else {
		pmadapter->main_lock_flag = MTRUE;
		if (pmadapter->mlan_processing) {
			pcb->moal_spin_unlock(pmadapter->pmoal_handle,
					      pmadapter->pmain_proc_lock);
			PRINTM(MEVENT, "wlan: wait main work done...\n");
			wlan_recv_event(
				wlan_get_priv(pmadapter, MLAN_BSS_ROLE_ANY),
				DEFAULT_LINK_IDX,
				MLAN_EVENT_ID_DRV_FLUSH_MAIN_WORK, MNULL);
		} else {
			pcb->moal_spin_unlock(pmadapter->pmoal_handle,
					      pmadapter->pmain_proc_lock);
		}
	}
}

/**
 *  @brief block rx process
 *
 *  @param pmadapter	A pointer to mlan_adapter structure
 *  @param block            MTRUE/MFALSE;
 *
 *  @return			N/A
 */
void mlan_block_rx_process(mlan_adapter *pmadapter, t_u8 block)
{
	pmlan_callbacks pcb = &pmadapter->callbacks;

	pcb->moal_spin_lock(pmadapter->pmoal_handle, pmadapter->prx_proc_lock);
	if (!block) {
		pmadapter->rx_lock_flag = MFALSE;
		pcb->moal_spin_unlock(pmadapter->pmoal_handle,
				      pmadapter->prx_proc_lock);
	} else {
		pmadapter->rx_lock_flag = MTRUE;
		if (pmadapter->mlan_rx_processing) {
			pcb->moal_spin_unlock(pmadapter->pmoal_handle,
					      pmadapter->prx_proc_lock);
			PRINTM(MEVENT, "wlan: wait rx work done...\n");
			wlan_recv_event(wlan_get_priv(pmadapter,
						      MLAN_BSS_ROLE_ANY),
					DEFAULT_LINK_IDX,
					MLAN_EVENT_ID_DRV_FLUSH_RX_WORK, MNULL);
		} else {
			pcb->moal_spin_unlock(pmadapter->pmoal_handle,
					      pmadapter->prx_proc_lock);
		}
	}
}

/**
 *  @brief The receive process
 *
 *  @param padapter	A pointer to mlan_adapter structure
 *  @param rx_pkts              A pointer to save receive pkts number
 *
 *  @return			MLAN_STATUS_SUCCESS or MLAN_STATUS_FAILURE
 */
mlan_status mlan_rx_process(t_void *padapter, t_u8 *rx_pkts)
{
	mlan_status ret = MLAN_STATUS_SUCCESS;
	mlan_adapter *pmadapter = (mlan_adapter *)padapter;
	pmlan_callbacks pcb;
	pmlan_buffer pmbuf;
	t_u8 limit = 0;
	t_u8 rx_num = 0;
	t_u32 in_ts_sec, in_ts_usec;

	ENTER();

	MASSERT(padapter);
	if (!padapter) {
		PRINTM(MERROR, "%s: null adpater pointer\n", __FUNCTION__);
		LEAVE();
		return MLAN_STATUS_FAILURE;
	}

	pcb = &pmadapter->callbacks;
	pcb->moal_spin_lock(pmadapter->pmoal_handle, pmadapter->prx_proc_lock);
	if (pmadapter->mlan_rx_processing || pmadapter->rx_lock_flag) {
		pmadapter->more_rx_task_flag = MTRUE;
		if (rx_pkts)
			*rx_pkts = 0;
		pcb->moal_spin_unlock(pmadapter->pmoal_handle,
				      pmadapter->prx_proc_lock);
		goto exit_rx_proc;
	} else {
		pmadapter->mlan_rx_processing = MTRUE;
		pcb->moal_spin_unlock(pmadapter->pmoal_handle,
				      pmadapter->prx_proc_lock);
	}
	if (rx_pkts)
		limit = *rx_pkts;

rx_process_start:
	/* Check for Rx data */
	while (MTRUE) {
		if (pmadapter->flush_data) {
			pmadapter->flush_data = MFALSE;
			wlan_flush_rxreorder_tbl(pmadapter);
		}
		pmadapter->callbacks.moal_spin_lock(
			pmadapter->pmoal_handle,
			pmadapter->rx_data_queue.plock);
		pmbuf = (pmlan_buffer)util_dequeue_list(
			pmadapter->pmoal_handle, &pmadapter->rx_data_queue,
			MNULL, MNULL);
		if (!pmbuf) {
			pmadapter->callbacks.moal_spin_unlock(
				pmadapter->pmoal_handle,
				pmadapter->rx_data_queue.plock);
			break;
		}
		pmadapter->rx_pkts_queued--;
		rx_num++;
		pmadapter->callbacks.moal_spin_unlock(
			pmadapter->pmoal_handle,
			pmadapter->rx_data_queue.plock);

		// rx_trace 6
		if (pmadapter->tp_state_on) {
			pmadapter->callbacks.moal_tp_accounting(
				pmadapter->pmoal_handle, pmbuf,
				6 /*RX_DROP_P2*/);
			pcb->moal_get_system_time(pmadapter->pmoal_handle,
						  &in_ts_sec, &in_ts_usec);
			pmbuf->extra_ts_sec = in_ts_sec;
			pmbuf->extra_ts_usec = in_ts_usec;
		}
		if (pmadapter->tp_state_drop_point == 6 /*RX_DROP_P2*/) {
			pmadapter->ops.data_complete(pmadapter, pmbuf, ret);
			goto rx_process_start;
		}

		if (!IS_PCIE(pmadapter->card_type) &&
		    pmadapter->delay_task_flag &&
		    (pmadapter->rx_pkts_queued < LOW_RX_PENDING)) {
			PRINTM(MEVENT, "Run\n");
			pmadapter->delay_task_flag = MFALSE;
			mlan_queue_main_work(pmadapter);
		}
#ifdef PCIE
		if (IS_PCIE(pmadapter->card_type) &&
		    pmadapter->delay_rx_data_flag &&
		    (pmadapter->rx_pkts_queued < LOW_RX_PENDING)) {
			PRINTM(MEVENT, "Run\n");
			pmadapter->delay_rx_data_flag = MFALSE;
			wlan_recv_event(wlan_get_priv(pmadapter,
						      MLAN_BSS_ROLE_ANY),
					DEFAULT_LINK_IDX,
					MLAN_EVENT_ID_DRV_DEFER_RX_DATA, MNULL);
		}
#endif
		pmadapter->ops.handle_rx_packet(pmadapter, pmbuf);
		if (limit && rx_num >= limit)
			break;
		if (pmadapter->rx_lock_flag)
			break;
	}
	if (rx_pkts)
		*rx_pkts = rx_num;
	pcb->moal_spin_lock(pmadapter->pmoal_handle, pmadapter->prx_proc_lock);
	if (pmadapter->more_rx_task_flag) {
		pmadapter->more_rx_task_flag = MFALSE;
		pcb->moal_spin_unlock(pmadapter->pmoal_handle,
				      pmadapter->prx_proc_lock);
		goto rx_process_start;
	}
	pmadapter->mlan_rx_processing = MFALSE;
	pcb->moal_tp_accounting_rx_param(pmadapter->pmoal_handle, 9, 0);
	pcb->moal_tp_accounting_rx_param(pmadapter->pmoal_handle, 10,
					 pmadapter->rx_pkts_queued);
	pcb->moal_spin_unlock(pmadapter->pmoal_handle,
			      pmadapter->prx_proc_lock);
exit_rx_proc:
	LEAVE();
	return ret;
}

#ifdef PCIE
/**
 * @brief Re-fill PMBUF at pending RDs of PCIE Rx Ring
 * @param padapter A pointer to mlan_adapter structure
 *
 */
static void mlan_refill_rx_ring(t_void *padapter)
{
	mlan_adapter *pmadapter = (mlan_adapter *)padapter;
	mlan_buffer *pmbuf;
	t_u32 reattach_fail = 0;
	/* Get 1st Failure RD index */
	t_s32 refill_index =
		util_scalar_read(pmadapter->pmoal_handle,
				 &pmadapter->rx_refill_start_index,
				 pmadapter->callbacks.moal_spin_lock,
				 pmadapter->callbacks.moal_spin_unlock);
	while (refill_index != MLAN_INVALID_TXRX_INDEX_VAL) {
		if (wlan_pcie_reattach_pmbuf(pmadapter, refill_index, &pmbuf) ==
		    MLAN_STATUS_SUCCESS) {
			reattach_fail = 0;
			/* Update WR PTR after Reattach success */
			wlan_pcie_rx_ring_move_rdwrptr(pmadapter, refill_index,
						       RX_WR_UPDATE);
			/*Re-fill till the Last (current) RD-index*/
			pmadapter->callbacks.moal_spin_lock(
				pmadapter->pmoal_handle,
				pmadapter->rx_refill_start_index.plock);
			if (refill_index == pmadapter->rx_refill_last_index) {
				util_scalar_write(
					pmadapter->pmoal_handle,
					&pmadapter->rx_refill_start_index,
					MLAN_INVALID_TXRX_INDEX_VAL, MNULL,
					MNULL);
				refill_index = MLAN_INVALID_TXRX_INDEX_VAL;
			} else {
				if (refill_index ==
				    (pmadapter->pcard_pcie->txrx_bd_size - 1))
					refill_index = 0;
				else
					refill_index = (refill_index + 1);
			}
			pmadapter->callbacks.moal_spin_unlock(
				pmadapter->pmoal_handle,
				pmadapter->rx_refill_start_index.plock);
		} else {
			/* need to exit, if we just loop here - in extreme OOM
			 * case need to free CPU for other works. re-fill work
			 * can continue on next main wq schedule.
			 */
			reattach_fail++;
			if (reattach_fail > 1500)
				return;
		}
	}
	return;
}
#endif

/**
 *  @brief clean up txrx
 *
 *  @param adapter	A pointer to mlan_adapter structure
 *
 *  @return		N/A
 */
static t_void wlan_free_txrx(pmlan_adapter pmadapter)
{
	t_u8 i;

	for (i = 0; i < pmadapter->priv_num; i++) {
		if (pmadapter->priv[i])
			wlan_clean_txrx(pmadapter->priv[i]);
	}
}

/**
 *  @brief The main process
 *
 *  @param padapter	A pointer to mlan_adapter structure
 *
 *  @return			MLAN_STATUS_SUCCESS or MLAN_STATUS_FAILURE
 */
mlan_status mlan_main_process(t_void *padapter)
{
	mlan_status ret = MLAN_STATUS_SUCCESS;
	mlan_adapter *pmadapter = (mlan_adapter *)padapter;
	pmlan_callbacks pcb;

	ENTER();

	MASSERT(padapter);
	if (!padapter) {
		PRINTM(MERROR, "%s: null adpater pointer\n", __FUNCTION__);
		LEAVE();
		return MLAN_STATUS_FAILURE;
	}

	pcb = &pmadapter->callbacks;

	pcb->moal_spin_lock(pmadapter->pmoal_handle,
			    pmadapter->pmain_proc_lock);

	/* Check if already processing */
	if (pmadapter->mlan_processing || pmadapter->main_lock_flag) {
		pmadapter->more_task_flag = MTRUE;
		pcb->moal_spin_unlock(pmadapter->pmoal_handle,
				      pmadapter->pmain_proc_lock);
		goto exit_main_proc;
	} else {
		pmadapter->mlan_processing = MTRUE;
		pmadapter->main_process_cnt++;
		pcb->moal_spin_unlock(pmadapter->pmoal_handle,
				      pmadapter->pmain_proc_lock);
	}
process_start:
	do {
		/* Is MLAN shutting down or not ready? */
		if ((pmadapter->hw_status == WlanHardwareStatusClosing) ||
		    (pmadapter->hw_status == WlanHardwareStatusNotReady))
			break;
		if (pmadapter->pending_ioctl) {
			wlan_process_pending_ioctl(pmadapter);
			pmadapter->pending_ioctl = MFALSE;
		}
		if (pmadapter->pending_disconnect_priv) {
			PRINTM(MEVENT, "Reset connect state\n");
			wlan_reset_connect_state(
				pmadapter->pending_disconnect_priv,
				pmadapter->pending_disconnect_priv->link_idx,
				MTRUE);
			pmadapter->pending_disconnect_priv = MNULL;
		}
		if (pmadapter->pending_clean) {
			PRINTM(MEVENT, "Cancel all pending cmd and txrx\n");
			wlan_cancel_all_pending_cmd(pmadapter, MFALSE);
			wlan_free_txrx(pmadapter);
			pmadapter->pending_clean = MFALSE;
		}
#if defined(SDIO)
		if (IS_SD(pmadapter->card_type)) {
			if (pmadapter->rx_pkts_queued > HIGH_RX_PENDING) {
				pcb->moal_tp_accounting_rx_param(
					pmadapter->pmoal_handle, 2, 0);
				PRINTM(MEVENT, "Pause\n");
				pmadapter->delay_task_flag = MTRUE;
				mlan_queue_rx_work(pmadapter);
				break;
			}
			/* Handle pending interrupts if any */
			if (pmadapter->ireg) {
				if (pmadapter->hs_activated == MTRUE)
					wlan_process_hs_config(pmadapter);
				pmadapter->ops.process_int_status(pmadapter, 0);
				if (pmadapter->data_received)
					mlan_queue_rx_work(pmadapter);
			}
		}
#endif
#ifdef PCIE
		if (IS_PCIE(pmadapter->card_type) &&
		    pmadapter->pcie_cmd_dnld_int) {
			pmadapter->pcie_cmd_dnld_int = MFALSE;
			mlan_process_pcie_interrupt_cb(pmadapter, RX_CMD_DNLD);
		}
		if (IS_PCIE(pmadapter->card_type) &&
		    pmadapter->pcie_event_int) {
			pmadapter->pcie_event_int = MFALSE;
			mlan_process_pcie_interrupt_cb(pmadapter, RX_EVENT);
		}
#endif

		/* wake up timeout happened */
		if ((pmadapter->ps_state == PS_STATE_SLEEP) &&
		    pmadapter->pm_wakeup_flag) {
			pmadapter->pm_wakeup_flag = MFALSE;
#if defined(SD9098) || defined(SD9177) || defined(SDAW693) || defined(SDIW610)
			if (IS_SD9098(pmadapter->card_type) ||
			    IS_SD9177(pmadapter->card_type) ||
			    IS_SDAW693(pmadapter->card_type) ||
			    IS_SDIW610(pmadapter->card_type)) {
				if (pmadapter->pm_wakeup_timeout == 2) {
					if (!pmadapter->ops
						     .wakeup_timeout_recovery(
							     pmadapter))
						continue;
				}
			}
#endif
			if (pmadapter->pm_wakeup_timeout > 2) {
				PRINTM(MERROR, "Wakeup card timeout!\n");
				wlan_recv_event(
					wlan_get_priv(pmadapter,
						      MLAN_BSS_ROLE_ANY),
					DEFAULT_LINK_IDX,
					MLAN_EVENT_ID_DRV_DBG_DUMP, MNULL);
			} else {
				pmadapter->ops.wakeup_card(pmadapter, MTRUE);
				pmadapter->pm_wakeup_fw_try = MTRUE;
				continue;
			}
		}
		/* Need to wake up the card ? */
		if ((pmadapter->ps_state == PS_STATE_SLEEP) &&
		    (pmadapter->pm_wakeup_card_req &&
		     !pmadapter->pm_wakeup_fw_try) &&
		    (wlan_is_cmd_pending(pmadapter) ||
		     !wlan_bypass_tx_list_empty(pmadapter) ||
		     !wlan_wmm_lists_empty(pmadapter))) {
			pmadapter->ops.wakeup_card(pmadapter, MTRUE);
			pmadapter->pm_wakeup_fw_try = MTRUE;
			continue;
		}
		if (IS_CARD_RX_RCVD(pmadapter) ||
		    (!pmadapter->cmd_sent &&
		     pmadapter->vdll_ctrl.pending_block)) {
			pmadapter->data_received = MFALSE;
			if (pmadapter->hs_activated == MTRUE) {
				PRINTM(MCMND, "hsae 0: main rx rcvd\n");
				pmadapter->is_hs_configured = MFALSE;
				wlan_host_sleep_activated_event(
					wlan_get_priv(pmadapter,
						      MLAN_BSS_ROLE_ANY),
					MFALSE);
			}
			pmadapter->pm_wakeup_fw_try = MFALSE;
			if (pmadapter->ps_state == PS_STATE_SLEEP)
				pmadapter->ps_state = PS_STATE_AWAKE;
			if (pmadapter->wakeup_fw_timer_is_set) {
				pcb->moal_stop_timer(
					pmadapter->pmoal_handle,
					pmadapter->pwakeup_fw_timer);
				pmadapter->wakeup_fw_timer_is_set = MFALSE;
			}
		} else {
			if (pmadapter->driver_status)
				break;
			/* We have tried to wakeup the card already */
			if (pmadapter->pm_wakeup_fw_try)
				break;
			/* Check if we need to confirm Sleep Request received
			 * previously
			 */
			if (pmadapter->ps_state == PS_STATE_PRE_SLEEP)
				if (!pmadapter->cmd_sent &&
				    !pmadapter->curr_cmd &&
				    !pmadapter->vdll_ctrl.pending_block)
					wlan_check_ps_cond(pmadapter,
							   DEFAULT_LINK_IDX);
			if (pmadapter->ps_state != PS_STATE_AWAKE ||
			    (pmadapter->tx_lock_flag == MTRUE))
				break;

			if (!wlan_is_data_pending(pmadapter) ||
			    wlan_is_tdls_link_chan_switching(
				    pmadapter->tdls_status) ||
			    wlan_11h_radar_detected_tx_blocked(pmadapter)) {
				if (pmadapter->cmd_sent ||
				    pmadapter->curr_cmd ||
				    !wlan_is_send_cmd_allowed(
					    pmadapter->tdls_status) ||
				    !wlan_is_cmd_pending(pmadapter)) {
					break;
				}
			}
		}

		/* Check for Cmd Resp */
		wlan_request_cmd_lock(pmadapter);
		if (pmadapter->cmd_resp_received) {
			pmadapter->cmd_resp_received = MFALSE;
			wlan_release_cmd_lock(pmadapter);

			wlan_process_cmdresp(pmadapter);

			/* call moal back when init_fw is done */
			if (pmadapter->hw_status ==
			    WlanHardwareStatusInitdone) {
				pmadapter->hw_status = WlanHardwareStatusReady;
				wlan_init_fw_complete(pmadapter);
			} else if (pmadapter->hw_status ==
				   WlanHardwareStatusGetHwSpecdone) {
				pmadapter->hw_status =
					WlanHardwareStatusInitializing;
				wlan_get_hw_spec_complete(pmadapter);
			}
		} else {
			wlan_release_cmd_lock(pmadapter);
		}

		/* Check for event */
#ifdef USB
		if (IS_USB(pmadapter->card_type))
			wlan_request_event_lock(pmadapter);
#endif
		if (pmadapter->event_received) {
			pmadapter->event_received = MFALSE;
#ifdef USB
			if (IS_USB(pmadapter->card_type))
				wlan_release_event_lock(pmadapter);
#endif
			wlan_process_event(pmadapter);
		}
#ifdef USB
		else {
			if (IS_USB(pmadapter->card_type))
				wlan_release_event_lock(pmadapter);
		}
#endif
		if (pmadapter->driver_status)
			continue;
		/* Check if we need to confirm Sleep Request received previously
		 */
		if (pmadapter->ps_state == PS_STATE_PRE_SLEEP)
			if (!pmadapter->cmd_sent && !pmadapter->curr_cmd &&
			    !pmadapter->vdll_ctrl.pending_block)
				wlan_check_ps_cond(pmadapter, DEFAULT_LINK_IDX);

		/*
		 * The ps_state may have been changed during processing of
		 * Sleep Request event.
		 */
		if ((pmadapter->ps_state == PS_STATE_SLEEP) ||
		    (pmadapter->ps_state == PS_STATE_PRE_SLEEP) ||
		    (pmadapter->ps_state == PS_STATE_SLEEP_CFM) ||
		    (pmadapter->tx_lock_flag == MTRUE)) {
			continue;
		}

#if defined(USB)
		if (IS_USB(pmadapter->card_type)) {
			if (pcb->moal_get_suspend_state(
				    pmadapter->pmoal_handle)) {
				PRINTM(MCMND,
				       "main_process: cannot send command or data while suspend\n");
				continue;
			}
		}
#endif

		/* in a case of race condition, download the VDLL block here */
		if (!pmadapter->cmd_sent &&
		    pmadapter->vdll_ctrl.pending_block) {
			wlan_download_vdll_block(
				pmadapter, pmadapter->vdll_ctrl.pending_block,
				pmadapter->vdll_ctrl.pending_block_len);
			pmadapter->vdll_ctrl.pending_block = MNULL;
		}
		if (!pmadapter->cmd_sent && !pmadapter->curr_cmd &&
		    wlan_is_send_cmd_allowed(pmadapter->tdls_status)) {
			if (wlan_exec_next_cmd(pmadapter) ==
			    MLAN_STATUS_FAILURE) {
				ret = MLAN_STATUS_FAILURE;
				break;
			}
		}

		if (!pmadapter->data_sent &&
		    !wlan_11h_radar_detected_tx_blocked(pmadapter) &&
		    !wlan_is_tdls_link_chan_switching(pmadapter->tdls_status) &&
		    !wlan_bypass_tx_list_empty(pmadapter)) {
			PRINTM(MINFO, "mlan_send_pkt(): deq(bybass_txq)\n");
			wlan_process_bypass_tx(pmadapter);
			if (pmadapter->hs_activated == MTRUE) {
				PRINTM(MCMND, "hsae 0: main bypss tx\n");
				pmadapter->is_hs_configured = MFALSE;
				wlan_host_sleep_activated_event(
					wlan_get_priv(pmadapter,
						      MLAN_BSS_ROLE_ANY),
					MFALSE);
			}
		}

		if (!wlan_wmm_lists_empty(pmadapter) &&
		    !wlan_11h_radar_detected_tx_blocked(pmadapter) &&
		    !wlan_is_tdls_link_chan_switching(pmadapter->tdls_status)) {
			wlan_wmm_process_tx(pmadapter);
			if (pmadapter->hs_activated == MTRUE) {
				PRINTM(MCMND, "hsae 0: main wmm tx\n");
				pmadapter->is_hs_configured = MFALSE;
				wlan_host_sleep_activated_event(
					wlan_get_priv(pmadapter,
						      MLAN_BSS_ROLE_ANY),
					MFALSE);
			}
		}

#ifdef STA_SUPPORT
		if (pmadapter->delay_null_pkt && !pmadapter->cmd_sent &&
		    !pmadapter->curr_cmd && !wlan_is_cmd_pending(pmadapter) &&
		    wlan_bypass_tx_list_empty(pmadapter) &&
		    wlan_wmm_lists_empty(pmadapter)) {
			if (wlan_send_null_packet(
				    wlan_get_priv(pmadapter, MLAN_BSS_ROLE_STA),
				    MRVDRV_TxPD_POWER_MGMT_NULL_PACKET |
					    MRVDRV_TxPD_POWER_MGMT_LAST_PACKET) ==
			    MLAN_STATUS_SUCCESS) {
				pmadapter->delay_null_pkt = MFALSE;
			}
			break;
		}
#endif
#ifdef PCIE
		if (IS_PCIE(pmadapter->card_type)) {
			if (pmadapter->pcard_pcie->reg->use_adma) {
				if (wlan_is_tx_pending(pmadapter)) {
					wlan_recv_event(
						wlan_get_priv(pmadapter,
							      MLAN_BSS_ROLE_ANY),
						DEFAULT_LINK_IDX,
						MLAN_EVENT_ID_DRV_DELAY_TX_COMPLETE,
						MNULL);
				}
			}
			/* Re-fill pending RDs of RxRing*/
			mlan_refill_rx_ring(pmadapter);
		}
#endif
	} while (MTRUE);

	pcb->moal_spin_lock(pmadapter->pmoal_handle,
			    pmadapter->pmain_proc_lock);
	if (pmadapter->more_task_flag == MTRUE) {
		pmadapter->more_task_flag = MFALSE;
		pcb->moal_spin_unlock(pmadapter->pmoal_handle,
				      pmadapter->pmain_proc_lock);
		goto process_start;
	}
	pmadapter->mlan_processing = MFALSE;
	pcb->moal_spin_unlock(pmadapter->pmoal_handle,
			      pmadapter->pmain_proc_lock);

exit_main_proc:
	if (pmadapter->hw_status == WlanHardwareStatusClosing)
		if (mlan_shutdown_fw(pmadapter) != MLAN_STATUS_SUCCESS)
			PRINTM(MERROR, "ERR:mlan_shutdown_fw failed\n");
	LEAVE();
	return ret;
}

#if 0
/**
 *  @brief Function to check if llde pkt type matches to defined pkt filter and mark those pkts
 *
 *  @param padapter	A pointer to mlan_adapter structure
 *  @param pmbuf		A pointer to mlan_buffer structure
 *
 *  @return			void
 */
static void mlan_check_llde_pkt_filter(mlan_adapter *pmadapter, pmlan_buffer pmbuf, t_u8 ip_protocol)
{
	t_u8 matched_filter = 0;
	t_u8 i = 0;

	if (!(pmadapter->llde_enabled &&
				(pmadapter->llde_mode == MLAN_11AXCMD_LLDE_MODE_EVENT_DRIVEN)))
	{
		return;
	}
	/* match iphone mac addr */
	if (pmadapter->llde_device_filter) {
		for (i = 0; i < pmadapter->llde_totalIPhones; i++) {
			if (memcmp(pmadapter, &pmadapter->llde_iphonefilters[i * MLAN_MAC_ADDR_LENGTH], (pmbuf->pbuf + pmbuf->data_offset), MLAN_MAC_ADDR_LENGTH) == 0) {
				matched_filter = 1;
				break;
			}
		}
	}
	if (matched_filter == 0) {
		/* check mac filter if iphone device filter not matched */
		for (i = 0; i < pmadapter->llde_totalMacFilters ; i++) {
			if (memcmp(pmadapter, &pmadapter->llde_macfilters[i * MLAN_MAC_ADDR_LENGTH], (pmbuf->pbuf + pmbuf->data_offset), MLAN_MAC_ADDR_LENGTH) == 0) {
				matched_filter = 1;
				break;
			}
		}
	}

	/* device address is matched, check packet type to mark it as special llde packet */
	if (matched_filter) {
		if ((pmadapter->llde_packet_type == LLDE_FILTER_PKT_ALL) ||
				((pmadapter->llde_packet_type & LLDE_FILTER_PKT_UDP) && (ip_protocol == MLAN_IP_PROTOCOL_UDP)))
		{
			pmbuf->flags |= MLAN_BUF_FLAG_LLDE_PKT_FILTER;
		} else if ((pmadapter->llde_packet_type & (LLDE_FILTER_PKT_TCP_ACK | LLDE_FILTER_PKT_TCP_DATA)) && (ip_protocol == MLAN_IP_PROTOCOL_TCP)) {
			/*TODO: identify TCP ACK and Data packets and set the MLAN_BUF_FLAG_LLDE_PKT_FILTER flag accordingly */
			pmbuf->flags |= MLAN_BUF_FLAG_LLDE_PKT_FILTER;

		} else if ((pmadapter->llde_packet_type & LLDE_FILTER_PKT_ICMP_PING) && (ip_protocol == MLAN_IP_PROTOCOL_ICMP)) {
			pmbuf->flags |= MLAN_BUF_FLAG_LLDE_PKT_FILTER;
		}
	}

	return;
}
#endif

/**
 *  @brief This function gets the link index for eapol packet
 *
 *  @param priv    A pointer to mlan_private structure
 *  @param pmbuf   A pointer to mlan_buffer structure
 *
 *  @return        link_idx
 */
static t_u8 mlan_get_eapol_link_idx(mlan_private *pmpriv, pmlan_buffer pmbuf)
{
	t_u8 link_idx = DEFAULT_LINK_IDX;
#ifdef UAP_SUPPORT
	sta_node *sta_ptr = MNULL;
#endif

	ENTER();

#ifdef UAP_SUPPORT
	if (pmpriv->bss_role == MLAN_BSS_ROLE_UAP) {
		sta_ptr = wlan_get_station_entry(
			pmpriv, pmbuf->pbuf + pmbuf->data_offset);
		if (sta_ptr)
			link_idx = sta_ptr->assoc_link_idx;
	}
#endif

#ifdef STA_SUPPORT
	if (pmpriv->bss_role == MLAN_BSS_ROLE_STA)
		link_idx = pmpriv->assoc_link_idx;
#endif

	LEAVE();
	return link_idx;
}

#ifdef UAP_SUPPORT
/**
 *  @brief 		Marks buffer with LLDE if matches pre-requisite
 *
 *  @param padapter	A pointer to mlan_adapter structure
 *  @param pmbuf	A pointer to mlan_buffer structure
 *
 *  @return		N/A
 */
static void mlan_apply_llde_pkt_filter(mlan_adapter *pmadapter,
				       pmlan_buffer pmbuf, t_u8 protocol)
{
	mlan_private *pmpriv = pmadapter->priv[pmbuf->bss_index];
	t_u8 matched_filter = 0;
	t_u8 addr[MLAN_MAC_ADDR_LENGTH];
	sta_node *sta_ptr = MNULL;
	t_u8 i = 0;

	if (!(pmadapter->llde_enabled))
		return;

	for (i = 0; i < pmadapter->llde_totalIPhones; i++) {
		if (memcmp(pmadapter,
			   &pmadapter->llde_iphonefilters[i *
							  MLAN_MAC_ADDR_LENGTH],
			   (pmbuf->pbuf + pmbuf->data_offset),
			   MLAN_MAC_ADDR_LENGTH) == 0) {
			matched_filter = 1;
			break;
		}
	}

	if (matched_filter == 0) {
		for (i = 0; i < pmadapter->llde_totalMacFilters; i++) {
			if (memcmp(pmadapter,
				   &pmadapter->llde_macfilters
					    [i * MLAN_MAC_ADDR_LENGTH],
				   (pmbuf->pbuf + pmbuf->data_offset),
				   MLAN_MAC_ADDR_LENGTH) == 0) {
				matched_filter = 1;
				break;
			}
		}
	}

	if (matched_filter) {
		if (protocol == MLAN_IP_PROTOCOL_ICMP) {
			pmbuf->flags |= MLAN_BUF_FLAG_LLDE_PKT_FILTER;
			return;
		}
		memcpy_ext(pmadapter, addr, pmbuf->pbuf + pmbuf->data_offset,
			   MLAN_MAC_ADDR_LENGTH, MLAN_MAC_ADDR_LENGTH);
		sta_ptr = wlan_get_station_entry(pmpriv, addr);
		if (sta_ptr && sta_ptr->is_dyn_llde) {
			if (pmbuf->flags & MLAN_BUF_FLAG_TCP_ACK) {
				// PRINTM(MMSG, "debug-llde %s %d 0x%x 0x%x\n",
				// __func__,__LINE__,addr[0], addr[1]);
				pmbuf->flags |= MLAN_BUF_FLAG_LLDE_PKT_FILTER;
			}
		}
	}

	return;
}
#endif

/**
 *  @brief Function to send packet
 *
 *  @param padapter	A pointer to mlan_adapter structure
 *  @param pmbuf		A pointer to mlan_buffer structure
 *
 *  @return			MLAN_STATUS_PENDING
 */
mlan_status mlan_send_packet(t_void *padapter, pmlan_buffer pmbuf)
{
	mlan_status ret = MLAN_STATUS_PENDING;
	mlan_adapter *pmadapter = (mlan_adapter *)padapter;
	mlan_private *pmpriv;
	t_u16 eth_type = 0;
	t_u8 ip_protocol = 0;
	t_u8 ra[MLAN_MAC_ADDR_LENGTH];
	tdlsStatus_e tdls_status;
	t_u8 msg_type = 0;

	ENTER();

	MASSERT(padapter && pmbuf);
	if (!padapter || !pmbuf) {
		PRINTM(MERROR, "%s: null pointer, adapter=%p, mbuf=%p\n",
		       __FUNCTION__, padapter, pmbuf);
		LEAVE();
		return MLAN_STATUS_FAILURE;
	}

	MASSERT(pmbuf->bss_index < pmadapter->priv_num);
	if (pmbuf->bss_index >= pmadapter->priv_num) {
		PRINTM(MERROR, "%s: Unexpected bss_index=%d (priv_num=%d)\n",
		       __FUNCTION__, pmbuf->bss_index, pmadapter->priv_num);
		LEAVE();
		return MLAN_STATUS_FAILURE;
	}

	pmbuf->flags |= MLAN_BUF_FLAG_MOAL_TX_BUF;
	pmpriv = pmadapter->priv[pmbuf->bss_index];
	if (!pmpriv)
		return MLAN_STATUS_FAILURE;
	if (pmbuf->data_offset > UINT32_MAX - MLAN_ETHER_PKT_TYPE_OFFSET)
		return MLAN_STATUS_FAILURE;
	eth_type = mlan_ntohs(read_u16_unaligned(
		pmadapter,
		&pmbuf->pbuf[pmbuf->data_offset + MLAN_ETHER_PKT_TYPE_OFFSET]));

#ifdef UAP_SUPPORT
	/** Identify ICMP packet from ETH_IP packet. ICMP packet in IP header
	 * Protocol field is 0x01 */
	/** Enable the ICMP_VIA_BYPASS_TXQ only if wacp_mode is enabled */
	if ((pmadapter->init_para.wacp_mode) &&
	    ((pmpriv->bss_role == MLAN_BSS_ROLE_UAP) &&
	     wlan_is_link_uap_bss_started(pmpriv))) {
		if (eth_type == MLAN_ETHER_PKT_TYPE_IPV6) {
			ip_protocol =
				*((t_u8 *)(pmbuf->pbuf + pmbuf->data_offset +
					   MLAN_ETHER_PKT_TYPE_OFFSET +
					   MLAN_IPV6_PROTOCOL_OFFSET));
		} else if (eth_type == MLAN_ETHER_PKT_TYPE_IP) {
			ip_protocol =
				*((t_u8 *)(pmbuf->pbuf + pmbuf->data_offset +
					   MLAN_ETHER_PKT_TYPE_OFFSET +
					   MLAN_IP_PROTOCOL_OFFSET));
		}

		if (eth_type == MLAN_ETHER_PKT_TYPE_IP ||
		    eth_type == MLAN_ETHER_PKT_TYPE_IPV6) {
			if (ip_protocol == MLAN_IP_PROTOCOL_ICMP) {
				pmbuf->priority = WMM_HIGHEST_PRIORITY;
				/** If LLDE Enabled, change the ICMP Prio to 6
				 */
				if (pmadapter->llde_enabled &&
				    (pmadapter->llde_mode ==
				     MLAN_11AXCMD_LLDE_MODE_EVENT_DRIVEN)) {
					pmbuf->priority =
						WMM_SECOND_HIGHEST_PRIORITY;
					// if (pmadapter->llde_packet_type &
					// LLDE_FILTER_PKT_ICMP_PING)
					//	pmbuf->flags |=
					//MLAN_BUF_FLAG_LLDE_PKT_FILTER;
				}
			}

#ifdef UAP_SUPPORT
			mlan_apply_llde_pkt_filter(pmadapter, pmbuf,
						   ip_protocol);
#endif
		}
	}
#endif

	if (pmbuf->flags & MLAN_BUF_FLAG_TCP_ACK) {
		PRINTM(MINFO,
		       "mclient: LLDE TCP ack, priority %u flags %x, mid %x\n",
		       pmbuf->priority, pmbuf->flags,
		       pmadapter->llde_packet_type);
	}

	if (eth_type == MLAN_ETHER_PKT_TYPE_TDLS_ACTION) {
		memcpy_ext(pmadapter, ra, pmbuf->pbuf + pmbuf->data_offset,
			   MLAN_MAC_ADDR_LENGTH, MLAN_MAC_ADDR_LENGTH);
		tdls_status = wlan_get_tdls_link_status(pmpriv, ra);
		if (wlan_is_tdls_link_setup(tdls_status) == MTRUE ||
		    !wlan_is_link_media_connected(pmpriv))
			pmbuf->flags |= MLAN_BUF_FLAG_TDLS;
	}
	if (eth_type == MLAN_ETHER_PKT_TYPE_EAPOL) {
		pmbuf->priority = 7;
		pmbuf->link_idx = mlan_get_eapol_link_idx(pmpriv, pmbuf);
		pmbuf->flags |= MLAN_BUF_FLAG_LINK_IDX;
		msg_type = mlan_get_eapol_msg_type(
			pmbuf->pbuf + pmbuf->data_offset, pmbuf->data_len);
		if (EAPOL_MSG_M4 == msg_type) {
			pmbuf->flags |= MLAN_BUF_FLAG_EAPOL4_PKT;
			wlan_recv_event(pmpriv, pmbuf->link_idx,
					MLAN_EVENT_ID_DRV_TX_EAPOL_M4, MNULL);
		}
		PRINTM_NETINTF(MMSG, pmpriv);
		PRINTM(MMSG, "wlan[%d]: Send EAPOL[%d] pkt to " MACSTR "\n",
		       pmbuf->link_idx, msg_type,
		       MAC2STR(pmbuf->pbuf + pmbuf->data_offset));
	}
	if (eth_type == MLAN_ETHER_PKT_TYPE_1905) {
		pmbuf->priority = 7;
		PRINTM_NETINTF(MINFO, pmpriv);
		PRINTM(MINFO, "wlan: Send 1905.1a pkt type: 0x%04x\n",
		       eth_type);
	}

	if (pmadapter->tp_state_on)
		pmadapter->callbacks.moal_tp_accounting(pmadapter->pmoal_handle,
							pmbuf->pdesc, 2);
	if (pmadapter->tp_state_drop_point == 2)
		return 0;

	if ((eth_type == MLAN_ETHER_PKT_TYPE_EAPOL) ||
	    (eth_type == MLAN_ETHER_PKT_TYPE_ARP) ||
	    (eth_type == MLAN_ETHER_PKT_TYPE_WAPI)
	    /** Send ICMP packet via bypass_txqueue to reduce long ping latency
	     */
	    || (ip_protocol == MLAN_IP_PROTOCOL_ICMP) ||
	    (eth_type == MLAN_ETHER_PKT_TYPE_TDLS_ACTION) ||
	    (eth_type == MLAN_ETHER_PKT_TYPE_1905) ||
	    (pmbuf->buf_type == MLAN_BUF_TYPE_RAW_DATA)
	    /* Adding the Ucast/Mcast pkt to bypass queue when flag is set*/
	    || (pmbuf->flags & MLAN_BUF_FLAG_MC_AGGR_PKT)

	) {
		wlan_add_buf_bypass_txqueue(pmadapter, pmbuf);
	} else {
		/* Transmit the packet*/
		wlan_wmm_add_buf_txqueue(pmadapter, pmbuf);
	}

	LEAVE();
	return ret;
}

/**
 *  @brief MLAN ioctl handler
 *
 *  @param adapter	A pointer to mlan_adapter structure
 *  @param pioctl_req	A pointer to ioctl request buffer
 *
 *  @return		MLAN_STATUS_SUCCESS/MLAN_STATUS_PENDING --success,
 * otherwise fail
 */
mlan_status mlan_ioctl(t_void *adapter, pmlan_ioctl_req pioctl_req)
{
	mlan_status ret = MLAN_STATUS_SUCCESS;
	pmlan_adapter pmadapter = (pmlan_adapter)adapter;
	pmlan_private pmpriv = MNULL;

	ENTER();

	if (pmadapter == MNULL) {
		LEAVE();
		return ret;
	}

	if (pioctl_req == MNULL) {
		PRINTM(MMSG, "set pending clean\n");
		pmadapter->pending_clean = MTRUE;
		goto exit;
	}
	pmpriv = pmadapter->priv[pioctl_req->bss_index];
	ret = pmpriv->ops.ioctl(adapter, pioctl_req);
exit:
	LEAVE();
	return ret;
}

#ifdef USB
/**
 *  @brief Packet send completion callback
 *
 *  @param padapter	A pointer to mlan_adapter structure
 *  @param pmbuf		A pointer to mlan_buffer structure
 *  @param port			Data port
 *  @param status		Callback status
 *
 *  @return			MLAN_STATUS_SUCCESS or MLAN_STATUS_FAILURE
 */
mlan_status mlan_write_data_async_complete(t_void *padapter, pmlan_buffer pmbuf,
					   t_u32 port, mlan_status status)
{
	mlan_status ret = MLAN_STATUS_SUCCESS;
	mlan_adapter *pmadapter = (mlan_adapter *)padapter;

	ENTER();

	if (port == pmadapter->tx_cmd_ep) {
		pmadapter->cmd_sent = MFALSE;
		PRINTM(MCMND, "mlan_write_data_async_complete: CMD\n");
#ifdef USB
		/* NULL out curr_cmd->cmdbuf before freeing pmbuf. For USB,
		 * cmdbuf == pmbuf (same allocation). This prevents any
		 * subsequent access via pcmd_node->cmdbuf after the buffer is
		 * freed.
		 */
		if (pmadapter->curr_cmd && pmadapter->curr_cmd->cmdbuf == pmbuf)
			pmadapter->curr_cmd->cmdbuf = MNULL;
#endif
		/* pmbuf was allocated by MLAN */
		wlan_free_mlan_buffer(pmadapter, pmbuf);
	} else {
		pmadapter->data_sent = MFALSE;
		wlan_update_port_status(pmadapter, port, MFALSE);
		PRINTM(MDATA, "mlan_write_data_async_complete: DATA(%d)\n",
		       port);
		ret = wlan_write_data_complete(pmadapter, pmbuf, status);
	}

	LEAVE();
	return ret;
}

/**
 *  @brief Packet receive handler
 *
 *  @param padapter	A pointer to mlan_adapter structure
 *  @param pmbuf		A pointer to mlan_buffer structure
 *  @param port			Data port
 *
 *  @return			MLAN_STATUS_SUCCESS or MLAN_STATUS_FAILURE or
 * MLAN_STATUS_PENDING
 */
mlan_status mlan_recv(t_void *padapter, pmlan_buffer pmbuf, t_u32 port)
{
	mlan_status ret = MLAN_STATUS_PENDING;
	mlan_adapter *pmadapter = (mlan_adapter *)padapter;
	t_u8 *pbuf;
	t_u32 len, recv_type;
	t_u32 event_cause = 0;
#ifdef DEBUG_LEVEL1
	t_u32 sec = 0, usec = 0;
#endif
	t_u32 max_rx_data_size = pmadapter->rx_buf_size;

	ENTER();

	MASSERT(padapter && pmbuf);
	if (!padapter || !pmbuf) {
		PRINTM(MERROR, "%s: null pointer, adapter=%p, mbuf=%p\n",
		       __FUNCTION__, padapter, pmbuf);
		LEAVE();
		return MLAN_STATUS_FAILURE;
	}

	if (pmadapter->hs_activated == MTRUE)
		wlan_process_hs_config(pmadapter);
	pbuf = pmbuf->pbuf + pmbuf->data_offset;
	len = pmbuf->data_len;

	MASSERT(len >= MLAN_TYPE_LEN);
	recv_type = read_u32_unaligned(pmadapter, pbuf);
	if (len < MLAN_TYPE_LEN) {
		PRINTM(MERROR, "%s: Unexpected data len %d\n", __FUNCTION__,
		       len);
		LEAVE();
		return MLAN_STATUS_FAILURE;
	}

	recv_type = *(t_u32 *)pbuf;
	recv_type = wlan_le32_to_cpu(recv_type);
	pbuf += MLAN_TYPE_LEN;
	len -= MLAN_TYPE_LEN;

	if (port == pmadapter->rx_cmd_ep) {
		switch (recv_type) {
		case MLAN_USB_TYPE_CMD:
			PRINTM_GET_SYS_TIME(MCMND, &sec, &usec);
			PRINTM(MCMND, "mlan_recv: CMD (%lu.%06lu)\n", sec,
			       usec);
			if (len > MRVDRV_SIZE_OF_CMD_BUFFER) {
				pmbuf->status_code = MLAN_ERROR_CMD_RESP_FAIL;
				ret = MLAN_STATUS_FAILURE;
				PRINTM(MERROR, "mlan_recv: CMD too large\n");
			} else if (!pmadapter->curr_cmd) {
				if (pmadapter->ps_state == PS_STATE_SLEEP_CFM) {
					pmbuf->data_offset += MLAN_TYPE_LEN;
					pmbuf->data_len -= MLAN_TYPE_LEN;
					wlan_process_sleep_confirm_resp(
						pmadapter,
						pmbuf->pbuf +
							pmbuf->data_offset,
						pmbuf->data_len);
					pmbuf->flags |=
						MLAN_BUF_FLAG_SLEEPCFM_RESP;
					ret = MLAN_STATUS_SUCCESS;

				} else {
					pmbuf->status_code =
						MLAN_ERROR_CMD_RESP_FAIL;
					ret = MLAN_STATUS_FAILURE;
				}
				PRINTM(MINFO, "mlan_recv: no curr_cmd\n");
			} else {
				wlan_request_cmd_lock(pmadapter);
				pmadapter->upld_len = len;
				pmbuf->data_offset += MLAN_TYPE_LEN;
				pmbuf->data_len -= MLAN_TYPE_LEN;
				pmadapter->curr_cmd->respbuf = pmbuf;
				pmadapter->cmd_resp_received = MTRUE;
				wlan_release_cmd_lock(pmadapter);
			}
			break;
		case MLAN_USB_TYPE_EVENT:
			MASSERT(len >= sizeof(t_u32));
			if (len < sizeof(t_u32)) {
				PRINTM(MERROR,
				       "%s: Unexpected data len %d when processing event\n",
				       __FUNCTION__, len);
				LEAVE();
				return MLAN_STATUS_FAILURE;
			}

			memmove(pmadapter, &event_cause, pbuf, sizeof(t_u32));
			pmadapter->event_cause = wlan_le32_to_cpu(event_cause);
			PRINTM_GET_SYS_TIME(MEVENT, &sec, &usec);
			PRINTM(MEVENT, "mlan_recv: EVENT 0x%x (%lu.%06lu)\n",
			       pmadapter->event_cause, sec, usec);
			pbuf += sizeof(t_u32);
			len -= sizeof(t_u32);
			if ((len > 0) && (len < MAX_EVENT_SIZE))
				memmove(pmadapter, pmadapter->event_body, pbuf,
					len);
			wlan_request_event_lock(pmadapter);
			/* remove 4 byte recv_type */
			pmbuf->data_offset += MLAN_TYPE_LEN;
			pmbuf->data_len -= MLAN_TYPE_LEN;
			pmadapter->event_received = MTRUE;
			pmadapter->pmlan_buffer_event = pmbuf;
			wlan_release_event_lock(pmadapter);
			/* MOAL to call mlan_main_process for processing */
			break;
		default:
			pmbuf->status_code = MLAN_ERROR_PKT_INVALID;
			ret = MLAN_STATUS_FAILURE;
			PRINTM(MERROR, "mlan_recv: unknown recv_type 0x%x\n",
			       recv_type);
			break;
		}
	} else if (port == pmadapter->rx_data_ep) {
		PRINTM_GET_SYS_TIME(MDATA, &sec, &usec);
		PRINTM(MDATA, "mlan_recv: DATA (%lu.%06lu)\n", sec, usec);
#if defined(USB)
		if (pmadapter->pcard_usb->usb_rx_deaggr.aggr_ctrl.enable) {
			max_rx_data_size = pmadapter->pcard_usb->usb_rx_deaggr
						   .aggr_ctrl.aggr_max;
			if (pmadapter->pcard_usb->usb_rx_deaggr.aggr_ctrl
				    .aggr_mode == MLAN_USB_AGGR_MODE_NUM) {
				max_rx_data_size *=
					MAX(MLAN_USB_MAX_PKT_SIZE,
					    pmadapter->pcard_usb->usb_rx_deaggr
						    .aggr_ctrl.aggr_align);
				max_rx_data_size = MAX(max_rx_data_size,
						       pmadapter->rx_buf_size);
			}
		}
#endif
		if (len > max_rx_data_size) {
			pmbuf->status_code = MLAN_ERROR_PKT_SIZE_INVALID;
			ret = MLAN_STATUS_FAILURE;
			PRINTM(MERROR, "mlan_recv: DATA too large\n");
		} else {
			pmadapter->upld_len = len;
			pmadapter->callbacks.moal_get_system_time(
				pmadapter->pmoal_handle, &pmbuf->in_ts_sec,
				&pmbuf->in_ts_usec);
			pmadapter->callbacks.moal_spin_lock(
				pmadapter->pmoal_handle,
				pmadapter->rx_data_queue.plock);
			util_enqueue_list_tail(pmadapter->pmoal_handle,
					       &pmadapter->rx_data_queue,
					       (pmlan_linked_list)pmbuf, MNULL,
					       MNULL);
			pmadapter->rx_pkts_queued++;
			pmadapter->callbacks.moal_spin_unlock(
				pmadapter->pmoal_handle,
				pmadapter->rx_data_queue.plock);
			pmadapter->data_received = MTRUE;
			mlan_queue_rx_work(pmadapter);
		}
	} else {
		pmbuf->status_code = MLAN_ERROR_PKT_INVALID;
		ret = MLAN_STATUS_FAILURE;
		PRINTM(MERROR, "mlan_recv: unknown port number 0x%x\n", port);
	}

	LEAVE();
	return ret;
}
#endif /* USB */

/**
 *  @brief Packet receive completion callback handler
 *
 *  @param padapter	A pointer to mlan_adapter structure
 *  @param pmbuf		A pointer to mlan_buffer structure
 *  @param status		Callback status
 *
 *  @return			MLAN_STATUS_SUCCESS
 */
mlan_status mlan_recv_packet_complete(t_void *padapter, pmlan_buffer pmbuf,
				      mlan_status status)
{
	mlan_adapter *pmadapter = (mlan_adapter *)padapter;

	ENTER();
	wlan_recv_packet_complete(pmadapter, pmbuf, status);
	LEAVE();
	return MLAN_STATUS_SUCCESS;
}

/**
 *  @brief select wmm queue
 *
 *  @param padapter	A pointer to mlan_adapter structure
 *  @param bss_num		BSS number
 *  @param tid			TID
 *
 *  @return			wmm queue priority (0 - 3)
 */
t_u8 mlan_select_wmm_queue(t_void *padapter, t_u8 bss_num, t_u8 tid)
{
	mlan_adapter *pmadapter = (mlan_adapter *)padapter;
	pmlan_private pmpriv = pmadapter->priv[bss_num];
	t_u8 ret;

	ENTER();
	ret = wlan_wmm_select_queue(pmpriv, tid);
	LEAVE();
	return ret;
}

/**
 *  @brief this function handle the amsdu packet after deaggreate.
 *
 *  @param padapter	A pointer to mlan_adapter structure
 *  @param pmbuf    A pointer to the deaggreated buf
 *  @param drop	    A pointer to return the drop flag.
 *
 *  @return			N/A
 */
void mlan_process_deaggr_pkt(t_void *padapter, pmlan_buffer pmbuf, t_u8 *drop)
{
	mlan_adapter *pmadapter = (mlan_adapter *)padapter;
	mlan_private *pmpriv;
	t_u16 eth_type = 0;

	*drop = MFALSE;
	pmpriv = pmadapter->priv[pmbuf->bss_index];
	eth_type = mlan_ntohs(read_u16_unaligned(
		pmadapter,
		&pmbuf->pbuf[pmbuf->data_offset + MLAN_ETHER_PKT_TYPE_OFFSET]));
	switch (eth_type) {
	case MLAN_ETHER_PKT_TYPE_EAPOL:
		PRINTM(MEVENT, "Recevie AMSDU EAPOL frame\n");
		if (pmpriv->sec_info.ewpa_enabled) {
			*drop = MTRUE;
			if (MLAN_STATUS_FAILURE ==
			    wlan_prepare_cmd(pmpriv, DEFAULT_LINK_IDX,
					     HostCmd_CMD_802_11_EAPOL_PKT, 0, 0,
					     MNULL, pmbuf)) {
				PRINTM(MERROR, "Preparing the CMD failed\n");
			}
			wlan_recv_event(pmpriv, DEFAULT_LINK_IDX,
					MLAN_EVENT_ID_DRV_DEFER_HANDLING,
					MNULL);
		}
		break;
	case MLAN_ETHER_PKT_TYPE_TDLS_ACTION:
		PRINTM(MEVENT, "Recevie AMSDU TDLS action frame\n");
		wlan_process_tdls_action_frame(pmpriv,
					       pmbuf->pbuf + pmbuf->data_offset,
					       pmbuf->data_len);
		break;
	default:
		break;
	}
	return;
}

/**
 *  @brief Set driver status
 *
 *  @param padapter	A pointer to mlan_adapter structure
 *  @param driver_status  Driver status
 *
 *  @return	N/A
 */
t_void mlan_set_driver_status(t_void *adapter, t_u8 driver_status)
{
	mlan_adapter *pmadapter = (mlan_adapter *)adapter;

	ENTER();
	if (pmadapter)
		pmadapter->driver_status = driver_status;
	LEAVE();
}

#if defined(SDIO) || defined(PCIE)
/**
 *  @brief This function gets interrupt status.
 *  @param msg_id only used for PCIE
 */
/**
 *  @param msg_id  A message id
 *  @param adapter  A pointer to mlan_adapter structure
 *  @return         MLAN_STATUS_FAILURE -- if the intererupt is not for us
 */
mlan_status mlan_interrupt(t_u16 msg_id, t_void *adapter)
{
	mlan_adapter *pmadapter = (mlan_adapter *)adapter;
	mlan_status ret;

	ENTER();
	ret = pmadapter->ops.interrupt(msg_id, pmadapter);
	LEAVE();
	return ret;
}
#endif

/**
 *  @brief This function check if nonce is all zero
 *
 *  @param buf      A pointer to EAPOL packet
 *  @param buf_len  EAPOL packet length
 *
 *  @return         MTRUE/MFALSE
 */
static t_u8 is_zero_nonce(t_u8 *buf, t_u16 buf_len)
{
	t_u8 *nonce;
	t_u8 i;
	if (buf_len < (EAPOL_KEY_NONCE_OFF + EAPOL_KEY_NONCE_LEN))
		return MFALSE;
	nonce = buf + EAPOL_KEY_NONCE_OFF;
	for (i = 0; i < EAPOL_KEY_NONCE_LEN; i++) {
		if (nonce[i] != 0x00)
			return MFALSE;
	}
	return MTRUE;
}

#ifdef UAP_SUPPORT
/**
 *  @brief This function validate is sta is apple sta
 *
 *  @param adapter	A pointer to mlan_adapter structure
 *  @param addr		MAC address to be searched
 *
 *  @return		1 - if apple sta, 0 - otherwise
 */
t_u8 mlan_is_llde_sta(t_void *padapter, const t_u8 *addr)
{
	pmlan_private priv = wlan_get_priv(padapter, MLAN_BSS_ROLE_UAP);
	sta_node *sta_ptr = MNULL;
	t_u8 mac[MLAN_MAC_ADDR_LENGTH];

	if (priv) {
		memcpy_ext(priv->adapter, mac, addr, MLAN_MAC_ADDR_LENGTH,
			   MLAN_MAC_ADDR_LENGTH);
		sta_ptr = wlan_get_station_entry(priv, mac);
		if (sta_ptr)
			return sta_ptr->is_apple_sta;
	}

	return 0;
}
#endif

/**
 *  @brief This function gets msg_type from EAPOL packet
 *
 *  @param pkt      A pointer to EAPOL packet
 *  @param pkt_len  packet length
 *
 *  @return        EAPOL msg_type
 */
t_u8 mlan_get_eapol_msg_type(t_u8 *pkt, t_u16 pkt_len)
{
	t_u16 key_info = 0;
	t_u8 is_pairwise = 0;
	t_u8 ack = 0;
	t_u8 mic = 0;
	t_u8 secure = 0;
	t_u8 msg_type = EAPOL_MSG_NONE;
	t_u8 nonce_zero = MFALSE;

	if (!pkt || (pkt_len < (EAPOL_KEY_INFO_OFF + 2)))
		return msg_type;

	key_info = ((t_u16)pkt[EAPOL_KEY_INFO_OFF] << 8) |
		   (t_u16)pkt[EAPOL_KEY_INFO_OFF + 1];

	if (key_info & EAPOL_KEY_INFO_REQUEST)
		return msg_type;

	if (key_info & EAPOL_KEY_INFO_TYPE)
		is_pairwise = MTRUE;
	if (key_info & EAPOL_KEY_INFO_ACK)
		ack = MTRUE;
	if (key_info & EAPOL_KEY_INFO_MIC)
		mic = MTRUE;
	if (key_info & EAPOL_KEY_INFO_SECURE)
		secure = MTRUE;

	nonce_zero = is_zero_nonce(pkt, pkt_len);

	if (is_pairwise) {
		/* PTK 4-Way Handshake */
		if (!mic && ack)
			msg_type = EAPOL_MSG_M1;
		else if (mic && !ack && !nonce_zero)
			msg_type = EAPOL_MSG_M2;
		else if (mic && ack && secure)
			msg_type = EAPOL_MSG_M3;
		else if (mic && !ack && secure && nonce_zero)
			msg_type = EAPOL_MSG_M4;
		else
			msg_type = EAPOL_MSG_NONE;
	} else {
		/* Group Key Handshake */
		if (ack && mic && secure)
			msg_type = EAPOL_MSG_GTK_1;
		else if (!ack && mic && secure)
			msg_type = EAPOL_MSG_GTK_2;
		else
			msg_type = EAPOL_MSG_NONE;
	}
	return msg_type;
}

/**
 *  @brief This function wakeup firmware.
 *
 *  @param adapter  A pointer to mlan_adapter structure
 *  @param keep_wakeup   keep wake up flag
 *  @return         N/A
 */
t_void mlan_pm_wakeup_card(t_void *adapter, t_u8 keep_wakeup)
{
	mlan_adapter *pmadapter = (mlan_adapter *)adapter;

	ENTER();
	if (keep_wakeup)
		pmadapter->ops.wakeup_card(pmadapter, MFALSE);
	pmadapter->keep_wakeup = keep_wakeup;

	LEAVE();
}

/**
 *  @brief This function check main_process status.
 *
 *  @param adapter  A pointer to mlan_adapter structure
 *  @return         MTRUE/MFALSE
 */
t_u8 mlan_is_main_process_running(t_void *adapter)
{
	mlan_adapter *pmadapter = (mlan_adapter *)adapter;
	pmlan_callbacks pcb = &pmadapter->callbacks;
	t_u8 ret = MFALSE;

	ENTER();
	pcb->moal_spin_lock(pmadapter->pmoal_handle,
			    pmadapter->pmain_proc_lock);

	/* Check if already processing */
	if (pmadapter->mlan_processing) {
		pmadapter->more_task_flag = MTRUE;
		ret = MTRUE;
	}
	pcb->moal_spin_unlock(pmadapter->pmoal_handle,
			      pmadapter->pmain_proc_lock);
	LEAVE();
	return ret;
}

#ifdef PCIE
/**
 *  @brief This function sets the PCIE interrupt mode.
 *
 *  @param adapter  A pointer to mlan_adapter structure
 *  @param int_mode PCIE interrupt type active
 *  @param func_num PCIE function num
 *  @return         N/A
 */
t_void mlan_set_int_mode(t_void *adapter, t_u32 int_mode, t_u8 func_num)
{
	mlan_adapter *pmadapter = (mlan_adapter *)adapter;

	ENTER();
	pmadapter->pcard_pcie->pcie_int_mode = int_mode;
	pmadapter->pcard_pcie->func_num = func_num;
	LEAVE();
}

/**
 *  @brief This function handle RX/EVENT/CMDRESP/TX_COMPLETE interrupt.
 *
 *  @param adapter  A pointer to mlan_adapter structure
 *  @param type     interrupt type
 *  @return         N/A
 */
void mlan_process_pcie_interrupt_cb(t_void *padapter, int type)
{
	mlan_adapter *pmadapter = (mlan_adapter *)padapter;
	pmlan_callbacks pcb = &pmadapter->callbacks;

	ENTER();

	if (type == RX_DATA) {
		if ((pmadapter->ps_state == PS_STATE_SLEEP) ||
		    (pmadapter->ps_state == PS_STATE_SLEEP_CFM)) {
			LEAVE();
			return;
		}

		if (pmadapter->rx_pkts_queued > HIGH_RX_PENDING) {
			pcb->moal_tp_accounting_rx_param(
				pmadapter->pmoal_handle, 2, 0);
			PRINTM(MEVENT, "Pause\n");
			pmadapter->delay_rx_data_flag = MTRUE;
			if (pmadapter->napi)
				mlan_queue_rx_work(pmadapter);
			else
				mlan_rx_process(pmadapter, MNULL);
			LEAVE();
			return;
		}
	} else if (type == TX_COMPLETE &&
		   ((pmadapter->ps_state == PS_STATE_SLEEP ||
		     pmadapter->ps_state == PS_STATE_SLEEP_CFM) ||
		    !wlan_is_tx_pending(pmadapter))) {
		LEAVE();
		return;
	} else if (type == RX_DATA_DELAY) {
		PRINTM(MEVENT, "Delay Rx DATA\n");
		pcb->moal_spin_lock(pmadapter->pmoal_handle,
				    pmadapter->pmlan_rx_lock);
		pmadapter->pcard_pcie->rx_pending = MFALSE;
		pcb->moal_spin_unlock(pmadapter->pmoal_handle,
				      pmadapter->pmlan_rx_lock);
		LEAVE();
		return;
	}
	pmadapter->ops.process_int_status(pmadapter, type);
	switch (type) {
	case RX_DATA: // Rx Data
		if (pmadapter->rx_pkts_queued) {
			if (pmadapter->napi)
				mlan_queue_rx_work(pmadapter);
			else
				mlan_rx_process(pmadapter, MNULL);
		}
		break;
	case TX_COMPLETE: // Tx data complete
		wlan_recv_event(wlan_get_priv(pmadapter, MLAN_BSS_ROLE_ANY),
				DEFAULT_LINK_IDX,
				MLAN_EVENT_ID_DRV_DEFER_HANDLING, MNULL);
		if (pmadapter->pcard_pcie->reg->use_adma) {
			if (wlan_is_tx_pending(pmadapter))
				wlan_recv_event(
					wlan_get_priv(pmadapter,
						      MLAN_BSS_ROLE_ANY),
					DEFAULT_LINK_IDX,
					MLAN_EVENT_ID_DRV_DELAY_TX_COMPLETE,
					MNULL);
		}
		break;
	case RX_CMD_RESP: // Rx CMD Resp
		if (mlan_main_process(pmadapter) == MLAN_STATUS_FAILURE)
			PRINTM(MERROR, "mlan_main_process failed.\n");
		break;
	case RX_CMD_DNLD:
	case RX_EVENT:
	default:
		break;
	}
	LEAVE();
	return;
}
#endif
