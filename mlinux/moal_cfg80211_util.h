/** @file moal_cfg80211_util.h
 *
 * @brief This file contains the CFG80211 vendor specific defines.
 *
 *
 * Copyright 2015-2021, 2024-2026 NXP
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
 *
 *  SPDX-License-Identifier: GPL-2.0
 *
 */

#ifndef _MOAL_CFGVENDOR_H_
#define _MOAL_CFGVENDOR_H_

#include "moal_main.h"

/* DRIVER_INTERFACE_VERSION is used for wifi_hal and driver backward/forward
 * compatibilty check.
 * During wifi_initialize, wifi_hal sends its interface
 * version(VHAL_INTERFACE_VERSION) to driver and requests
 * DRIVER_INTERFACE_VERSION. These versions are used further to ensure
 * compatibility on both sides.
 */
#define DRIVER_INTERFACE_VERSION 1

#if KERNEL_VERSION(3, 14, 0) <= CFG80211_VERSION_CODE
#define RING_NAME_MAX 32
typedef int wifi_ring_buffer_id;

#define VALID_RING(id) (id >= 0 && id < RING_ID_MAX)

/** WiFi ring control structure */
typedef struct _wifi_ring_ctrl {
	/** Written bytes */
	t_u32 written_bytes;
	/** Read Bytes */
	t_u32 read_bytes;
	/** Written records */
	t_u32 written_records;
} ring_buffer_ctrl;

enum ring_state {
	/** ring is not initialized*/
	RING_STOP = 0,
	/** ring is live and logging*/
	RING_ACTIVE,
	/** ring is initialized but not logging*/
	RING_SUSPEND,
};

/** WiFi ring buffer sttructure */
typedef struct _wifi_ring_buffer {
	/** Ring ID */
	wifi_ring_buffer_id ring_id;
	/** Ring name */
	t_u8 name[RING_NAME_MAX];
	/** Ring size */
	t_u32 ring_size;
	/** Write pointer */
	t_u32 wp;
	/** Read pointer */
	t_u32 rp;
	/** Log level */
	t_u32 log_level;
	/** Threshold */
	t_u32 threshold;
	/** Ring buffer */
	void *ring_buf;
	/** Lock */
	spinlock_t lock;
	/** Buffer control */
	ring_buffer_ctrl ctrl;
	/** Ring state */
	enum ring_state state;
	/** Delayed work */
	struct delayed_work work;
	/** Interval */
	unsigned long interval;
	/** Moal priv */
	moal_private *priv;
} wifi_ring_buffer;

#define VERBOSE_RING_NAME "verbose"
#define EVENT_RING_NAME "event"

#define DEFAULT_RING_BUFFER_SIZE 1024

#define TLV_LOG_HEADER_LEN 4

#define WIFI_LOGGER_MEMORY_DUMP_SUPPORTED MBIT(0) /* Memory dump of Fw*/
#define WIFI_LOGGER_PER_PACKET_TX_RX_STATUS_SUPPORT MBIT(1) /*PKT status*/
#define WIFI_LOGGER_CONNECT_EVENT_SUPPORTED MBIT(2) /* connectivity event*/
#define WIFI_LOGGER_POWER_EVENT_SUPPORTED MBIT(3) /* Power of driver*/
#define WIFI_LOGGER_WAKE_LOCK_SUPPORTED MBIT(4) /* Wake lock of driver*/
#define WIFI_LOGGER_VERBOSE_SUPPORTED MBIT(5) /*verbose log of Fw*/
#define WIFI_LOGGER_WATCHDOG_TIMER_SUPPORTED                                   \
	MBIT(6) /*monitor the health of Fw*/

/**
 * Parameters of wifi logger events are TLVs
 * Event parameters tags are defined as:
 */
#define WIFI_TAG_VENDOR_SPECIFIC 0 // take a byte stream as parameter
#define WIFI_TAG_BSSID 1 // takes a 6 bytes MAC address as parameter
#define WIFI_TAG_ADDR 2 // takes a 6 bytes MAC address as parameter
#define WIFI_TAG_SSID 3 // takes a 32 bytes SSID address as parameter
#define WIFI_TAG_STATUS 4 // takes an integer as parameter
#define WIFI_TAG_REASON_CODE 14 // take a reason code as per 802.11 as parameter
#define WIFI_TAG_RSSI 21 // take an integer as parameter
#define WIFI_TAG_CHANNEL 22 // take an integer as parameter

#define RING_ENTRY_SIZE (sizeof(wifi_ring_buffer_entry))
#define ENTRY_LENGTH(hdr) (hdr->entry_size + RING_ENTRY_SIZE)
#define READ_AVAIL_SPACE(ring)                                                 \
	(ring->ctrl.written_bytes - ring->ctrl.read_bytes)

enum logger_attributes {
	ATTR_WIFI_LOGGER_INVALID = 0,
	ATTR_WIFI_LOGGER_RING_ID,
	ATTR_WIFI_LOGGER_FLAGS,
	ATTR_WIFI_LOGGER_VERBOSE_LEVEL,
	ATTR_WIFI_LOGGER_MIN_DATA_SIZE,
	ATTR_RING_BUFFER_STATUS,
	ATTR_NUM_RINGS,
	ATTR_WIFI_LOGGER_FEATURE_SET,
	ATTR_WIFI_LOGGER_MAX_INTERVAL_SEC,
	ATTR_RING_BUFFER,
	ATTR_NAME,
	ATTR_MEM_DUMP,
	ATTR_ERR_CODE,
	ATTR_RING_DATA,
	ATTR_WAKE_REASON_STAT,
	ATTR_PACKET_FATE_TX,
	ATTR_PACKET_FATE_RX,
	ATTR_PACKET_FATE_DATA,
	ATTR_FW_DUMP_PATH = 20,
	ATTR_DRV_DUMP_PATH = 21,
	ATTR_WIFI_LOGGER_AFTER_LAST,
	ATTR_WIFI_LOGGER_MAX = ATTR_WIFI_LOGGER_AFTER_LAST - 1
};

/* Below events refer to the wifi_connectivity_event ring and shall be supported
 */
enum {
	WIFI_EVENT_ASSOCIATION_REQUESTED = 0,
	WIFI_EVENT_AUTH_COMPLETE,
	WIFI_EVENT_ASSOC_COMPLETE,
};

enum {
	/* set for binary entries */
	RING_BUFFER_ENTRY_FLAGS_HAS_BINARY = (1 << (0)),
	/* set if 64 bits timestamp is present */
	RING_BUFFER_ENTRY_FLAGS_HAS_TIMESTAMP = (1 << (1))
};

enum {
	ENTRY_TYPE_CONNECT_EVENT = 1,
	ENTRY_TYPE_PKT,
	ENTRY_TYPE_WAKE_LOCK,
	ENTRY_TYPE_POWER_EVENT,
	ENTRY_TYPE_DATA
};

/** WiFi ring buffer entry structure */
typedef struct {
	/** size of payload excluding the header */
	t_u16 entry_size;
	/** Flags */
	t_u8 flags;
	/** entry type */
	t_u8 type;
	/** present if has_timestamp bit is set. */
	t_u64 timestamp;
} __attribute__((packed)) wifi_ring_buffer_entry;

/** WiFi ring buffer status structure*/
typedef struct _wifi_ring_buffer_status {
	/** Ring name */
	t_u8 name[RING_NAME_MAX];
	/** Flag */
	t_u32 flag;
	/** Ring ID */
	wifi_ring_buffer_id ring_id;
	/** Buffer size */
	t_u32 ring_buffer_byte_size;
	/** Verbose Level */
	t_u32 verbose_level;
	/** Written bytes */
	t_u32 written_bytes;
	/** Read bytes */
	t_u32 read_bytes;
	/** Written records */
	t_u32 written_records;
} wifi_ring_buffer_status;

/** TLV log structure */
typedef struct {
	/** Tag */
	u16 tag;
	/** Length of value*/
	u16 length;
	/** Value */
	u8 value[];
} __attribute__((packed)) tlv_log;

/** WiFi ring buffer driver structure */
typedef struct {
	/** event */
	u16 event;
	/** TLV log structure array */
	tlv_log tlvs[];
	/** separate parameter structure per event to be provided and optional
	 * data the event_data is expected to include an official android part,
	 * with some parameter as transmit rate, num retries, num scan result
	 * found etc... as well, event_data can include a vendor proprietary
	 * part which is understood by the developer only
	 */
} __attribute__((packed)) wifi_ring_buffer_driver_connectivity_event;

int woal_ring_event_logger(moal_private *priv, int ring_id,
			   pmlan_event pmevent);

int woal_wake_reason_logger(moal_private *priv,
			    mlan_ds_hs_wakeup_reason wake_reason);

#define MD5_PREFIX_LEN 4
#define MAX_FATE_LOG_LEN 32
#define MAX_FRAME_LEN_ETHERNET 1518
#define MAX_FRAME_LEN_80211_MGMT 2352

/** packet_fate_packet_type */
typedef enum {
	PACKET_TYPE_TX,
	PACKET_TYPE_RX,
} packet_fate_packet_type;

/** packet fate frame_type */
typedef enum {
	FRAME_TYPE_UNKNOWN,
	FRAME_TYPE_ETHERNET_II,
	FRAME_TYPE_80211_MGMT,
} frame_type;

/** wifi_tx_packet_fate */
typedef enum {
	/** Sent over air and ACKed. */
	TX_PKT_FATE_ACKED,

	/** Sent over air but not ACKed. (Normal for broadcast/multicast.) */
	TX_PKT_FATE_SENT,

	/** Queued within firmware, but not yet sent over air. */
	TX_PKT_FATE_FW_QUEUED,

	/** Dropped by firmware as invalid. E.g. bad source address, bad
	 *  checksum, or invalid for current state.
	 */
	TX_PKT_FATE_FW_DROP_INVALID,

	/** Dropped by firmware due to lack of buffer space. */
	TX_PKT_FATE_FW_DROP_NOBUFS,

	/** Dropped by firmware for any other reason. Includes frames that were
	 *  sent by driver to firmware, but unaccounted for by firmware.
	 */
	TX_PKT_FATE_FW_DROP_OTHER,

	/** Queued within driver, not yet sent to firmware. */
	TX_PKT_FATE_DRV_QUEUED,

	/** Dropped by driver as invalid. E.g. bad source address, or invalid
	 *  for current state.
	 */
	TX_PKT_FATE_DRV_DROP_INVALID,

	/** Dropped by driver due to lack of buffer space. */
	TX_PKT_FATE_DRV_DROP_NOBUFS,

	/** Dropped by driver for any other reason. */
	TX_PKT_FATE_DRV_DROP_OTHER,
} wifi_tx_packet_fate;

/** wifi_rx_packet_fate */
typedef enum {
	/** Valid and delivered to network stack (e.g., netif_rx()). */
	RX_PKT_FATE_SUCCESS,

	/** Queued within firmware, but not yet sent to driver. */
	RX_PKT_FATE_FW_QUEUED,

	/** Dropped by firmware due to host-programmable filters. */
	RX_PKT_FATE_FW_DROP_FILTER,

	/** Dropped by firmware as invalid. E.g. bad checksum, decrypt failed,
	 *  or invalid for current state.
	 */
	RX_PKT_FATE_FW_DROP_INVALID,

	/** Dropped by firmware due to lack of buffer space. */
	RX_PKT_FATE_FW_DROP_NOBUFS,

	/** Dropped by firmware for any other reason. */
	RX_PKT_FATE_FW_DROP_OTHER,

	/** Queued within driver, not yet delivered to network stack. */
	RX_PKT_FATE_DRV_QUEUED,

	/** Dropped by driver due to filter rules. */
	RX_PKT_FATE_DRV_DROP_FILTER,

	/** Dropped by driver as invalid. E.g. not permitted in current state.
	 */
	RX_PKT_FATE_DRV_DROP_INVALID,

	/** Dropped by driver due to lack of buffer space. */
	RX_PKT_FATE_DRV_DROP_NOBUFS,

	/** Dropped by driver for any other reason. */
	RX_PKT_FATE_DRV_DROP_OTHER,
} wifi_rx_packet_fate;

/** frame_info_i */
typedef struct {
	/** Payload Type */
	frame_type payload_type;
	/** Driver timestamp in uS */
	u32 driver_timestamp_usec;
	/** FW timestamp in uS */
	u32 firmware_timestamp_usec;
	/** Frame Length */
	u32 frame_len;
} frame_info_i;

/** wifi_tx_report_i */
typedef struct {
	/** MD5 prefix */
	char md5_prefix[MD5_PREFIX_LEN];
	/** TX packet fate */
	wifi_tx_packet_fate fate;
	/** frame information */
	frame_info_i frame_inf;
} wifi_tx_report_i;

/** wifi_rx_report_i */
typedef struct {
	/** MD5 prefix */
	char md5_prefix[MD5_PREFIX_LEN];
	/** TX packet fate */
	wifi_rx_packet_fate fate;
	/** frame information */
	frame_info_i frame_inf;
} wifi_rx_report_i;

/** packet_fate_report_t */
typedef struct packet_fate_report_t {
	union {
		wifi_tx_report_i tx_report_i;
		wifi_rx_report_i rx_report_i;
	} u;
} PACKET_FATE_REPORT;

int woal_packet_fate_monitor(moal_private *priv,
			     packet_fate_packet_type pkt_type, t_u8 fate,
			     frame_type payload_type,
			     t_u32 driver_timestamp_usec,
			     t_u32 firmware_timestamp_usec, t_u8 *data,
			     t_u32 len);

/** =========== Define Copied from apf.h START =========== */
/* Number of memory slots, see ldm/stm instructions. */
#define MEM_ITEMS 16
/* Upon program execution starting some memory slots are prefilled: */
/* 4*([APF_FRAME_HEADER_SIZE]&15) */
#define MEM_OFFSET_IPV4_HEADER_SIZE 13
/* Size of packet in bytes. */
#define MEM_OFFSET_PKT_SIZE 14
/* Age since filter installed in seconds. */
#define MEM_OFFSET_FILTER_AGE 15

/* Leave 0 opcode unused as it's a good indicator of accidental incorrect
 * execution (e.g. data).
 */

/* === v6 return codes === */
#define APF_V6_DROP 0
#define APF_V6_PASS 1
#define APF_V6_EXCEPTION 2

/* === EXT opcodes (subset) === */
/* Extended v6 opcodes */
#define EWRITE1_EXT_OPCODE 38
#define EWRITE2_EXT_OPCODE 39
#define EWRITE4_EXT_OPCODE 40
#define EPKTDATACOPYR1_EXT_OPCODE 42

/* Core opcodes (top 5 bits of insn) */
#ifndef PASSDROP_OPCODE
#define PASSDROP_OPCODE 0 /* AOSP: pass/drop + optional counter */
#endif
#ifndef LDB_OPCODE
#define LDB_OPCODE 1
#define LDH_OPCODE 2
#define LDW_OPCODE 3
#define LDBX_OPCODE 4
#define LDHX_OPCODE 5
#define LDWX_OPCODE 6
#define ADD_OPCODE 7
#define MUL_OPCODE 8
#define DIV_OPCODE 9
#define AND_OPCODE 10
#define OR_OPCODE 11
#define SH_OPCODE 12
#define LI_OPCODE 13
#define JMP_OPCODE 14
#define JEQ_OPCODE 15
#define JNE_OPCODE 16
#define JGT_OPCODE 17
#define JLT_OPCODE 18
#define JSET_OPCODE 19
#define JBSMATCH_OPCODE 20 /* aka “JNEBS” in your code */
#define EXT_OPCODE 21
#define LDDW_OPCODE 22
#define STDW_OPCODE 23
#define WRITE_OPCODE 24
#define PKTDATACOPY_OPCODE 25
#endif

/* Extended opcodes (imm when op == EXT_OPCODE) */
#ifndef LDM_EXT_OPCODE
#define LDM_EXT_OPCODE 0
#define STM_EXT_OPCODE 16
#define NOT_EXT_OPCODE 32
#define NEG_EXT_OPCODE 33
#define SWAP_EXT_OPCODE 34
#define MOV_EXT_OPCODE 35
#define ALLOCATE_EXT_OPCODE 36
#define TRANSMIT_EXT_OPCODE 37
#define EWRITE1_EXT_OPCODE 38 /* already defined above; keep same */
#define EWRITE2_EXT_OPCODE 39
#define EWRITE4_EXT_OPCODE 40
#define EPKTDATACOPYIMM_EXT_OPCODE 41
#define EPKTDATACOPYR1_EXT_OPCODE 42
#define EXCEPTIONBUFFER_EXT_OPCODE 48
#endif

#ifndef NXP_PASSDROP_OPCODE
#define NXP_PASSDROP_OPCODE PASSDROP_OPCODE
#endif
#ifndef NXP_LDB_OPCODE
#define NXP_LDB_OPCODE LDB_OPCODE
#define NXP_LDH_OPCODE LDH_OPCODE
#define NXP_LDW_OPCODE LDW_OPCODE
#define NXP_LDBX_OPCODE LDBX_OPCODE
#define NXP_LDHX_OPCODE LDHX_OPCODE
#define NXP_LDWX_OPCODE LDWX_OPCODE
#define NXP_ADD_OPCODE ADD_OPCODE
#define NXP_MUL_OPCODE MUL_OPCODE
#define NXP_DIV_OPCODE DIV_OPCODE
#define NXP_AND_OPCODE AND_OPCODE
#define NXP_OR_OPCODE OR_OPCODE
#define NXP_SH_OPCODE SH_OPCODE
#define NXP_LI_OPCODE LI_OPCODE
#define NXP_JMP_OPCODE JMP_OPCODE
#define NXP_JEQ_OPCODE JEQ_OPCODE
#define NXP_JNE_OPCODE JNE_OPCODE
#define NXP_JGT_OPCODE JGT_OPCODE
#define NXP_JLT_OPCODE JLT_OPCODE
#define NXP_JSET_OPCODE JSET_OPCODE
#define NXP_JNEBS_OPCODE JBSMATCH_OPCODE
#define NXP_EXT_OPCODE EXT_OPCODE
#define NXP_LDDW_OPCODE LDDW_OPCODE
#define NXP_STDW_OPCODE STDW_OPCODE
#define NXP_WRITE_OPCODE WRITE_OPCODE
#define NXP_PKTDATACOPY_OPCODE PKTDATACOPY_OPCODE
#define NXP_LDM_EXT_OPCODE LDM_EXT_OPCODE
#define NXP_STM_EXT_OPCODE STM_EXT_OPCODE
#define NXP_NOT_EXT_OPCODE NOT_EXT_OPCODE
#define NXP_NEG_EXT_OPCODE NEG_EXT_OPCODE
#define NXP_SWAP_EXT_OPCODE SWAP_EXT_OPCODE
#define NXP_MOV_EXT_OPCODE MOV_EXT_OPCODE
#endif

/* Map the unprefixed EXT names used later in the switch to AOSP values */
#ifndef LDM_EXT_OPCODE
#define LDM_EXT_OPCODE LDM_EXT_OPCODE /* self-guard */
#endif
/* (others already defined above) */

/* Keep your memory count symbol working if only MEM_ITEMS is local */
#ifndef V6_MEMORY_ITEMS
#ifdef MEM_ITEMS
#define V6_MEMORY_ITEMS MEM_ITEMS
#else
#define V6_MEMORY_ITEMS 16
#endif
#endif

#define GET_OPCODE(i) (((i) >> 3) & 31)
#define GET_REGISTER(i) ((i)&1)
#define GET_IMM_LENGTH(i) (((i) >> 1) & 3)
/** =========== Define Copied from apf.h END =========== */

/** =========== Define Copied from apf_interpreter.h START =========== */
/**
 * Version of APF instruction set processed by accept_packet().
 * Should be returned by wifi_get_packet_filter_info.
 */
#if (defined(ANDROID_SDK_VERSION) && ANDROID_SDK_VERSION >= 34)
#define APF_VERSION 6000 // Updated to 6.0 for VSR compliance
#else
#define APF_VERSION 4 // Updated to 4 for older SDKs
#endif

struct woal_apf_counters {
	u32 dropped_ipv6_ns_invalid;
	u32 passed_ipv6_icmp;
};

struct woal_apf_ctx {
	spinlock_t lock;
	u8 *ram; /* shadow APF RAM */
	u32 ram_len; /* capability: max length (e.g., 2048) */
	u32 prog_size; /* last installed program length */
	u32 gen; /* increments on every install */

	/* Pre-allocated buffers for performance */
	u8 *tmp_ram; /* temp buffer for packet processing */
	u8 *shim_buf; /* pre-allocated L2 header shim buffer */
	u32 shim_buf_len; /* size of shim buffer */

	ktime_t installed_at; /* for FILTER_AGE_SECONDS */
	u32 pkts_since_install; /* NEW: counts packets after install */
	/* simple mode flags for CTS: */
	bool drop_icmp6_echo_reply_any; /* enable driver-drop for Echo Reply */

	struct woal_apf_counters ctr;
};

struct apf_v6_ctx {
	t_u8 *prog_u8;
	t_u32 prog_len;
	t_u32 ram_len;
	const t_u8 *pkt;
	t_u32 pkt_len;
	t_u32 pc;
	t_u32 R[2];
	t_u32 mem[V6_MEMORY_ITEMS];
	bool v6_jmpdata_seen;
	void *caller_ctx;
	t_u8 *tx_buf; // allocated TX buffer
	t_u32 tx_cap; // capacity
	t_u32 tx_wp; // write pointer (also mirrored in
		     // mem[V6_SLOT_TXBUF_OFFSET])
};

/** =========== Define Copied from apf_interpreter.h END =========== */

/** =========== Define Copied from apf_interpreter.c START =========== */
/* Return code indicating "packet" should accepted. */
#define PASS_PKT 1
/* Return code indicating "packet" should be dropped. */
#define DROP_PKT 0
/* If "c" is of an unsigned type, generate a compile warning that gets promoted
 * to an error. This makes bounds checking simpler because ">= 0" can be
 * avoided. Otherwise adding superfluous ">= 0" with unsigned expressions
 * generates compile warnings.
 */
#define ENFORCE_UNSIGNED(c) ((c) == (uint32_t)(c))
/** =========== Define Copied from apf_interpreter.c END =========== */

/** depend on the format of skb->data */
#define APF_FRAME_HEADER_SIZE 14
#define PACKET_FILTER_MAX_LEN 4096

#ifndef APF_TEST_MIRROR_BASE
#define APF_TEST_MIRROR_BASE 500
#endif

enum {
	PACKET_FILTER_STATE_INIT = 0,
	PACKET_FILTER_STATE_STOP,
	PACKET_FILTER_STATE_START,
};

/* Packet filter vendor attrs (SET / CAPA / READ) */
enum nxp_attr_packet_filter {
	ATTR_PACKET_FILTER_INVALID = 0,
	ATTR_PACKET_FILTER_TOTAL_LENGTH, /* u32 */
	ATTR_PACKET_FILTER_PROGRAM, /* NLA_NUL_STRING (ASCII-hex) */
	ATTR_PACKET_FILTER_VERSION, /* u32 (reply) */
	ATTR_PACKET_FILTER_DATA, /* binary (reply for READ) */
	ATTR_PACKET_FILTER_MAX_LEN, /* u32 (reply) */
	ATTR_PACKET_FILTER_MAX,
};

/* READ sub-cmd specific attrs used by HAL */
enum nxp_attr_apf_read {
	NXP_ATTR_APF_READ_INVALID = 0,
	NXP_ATTR_APF_SRC_OFFSET, /* u32 */
	NXP_ATTR_APF_LENGTH, /* u32 */
	NXP_ATTR_APF_READ_MAX,
};

/** Packet filter structure */
typedef struct _packet_filter {
	spinlock_t lock;
	t_u8 state;
	t_u8 packet_filter_program[PACKET_FILTER_MAX_LEN];
	t_u32 packet_filter_len;
	t_u32 packet_filter_version;
	t_u32 packet_filter_max_len;
} packet_filter;

int woal_filter_packet(moal_private *priv, t_u8 *data, t_u32 len,
		       t_u32 filter_age);

int woal_init_wifi_hal(moal_private *priv);
int woal_deinit_wifi_hal(moal_private *priv);

#define ATTRIBUTE_U32_LEN (nla_total_size(NLA_HDRLEN + 4))
#define VENDOR_ID_OVERHEAD ATTRIBUTE_U32_LEN
#define VENDOR_SUBCMD_OVERHEAD ATTRIBUTE_U32_LEN
#define VENDOR_DATA_OVERHEAD (nla_total_size(NLA_HDRLEN))

#define VENDOR_REPLY_OVERHEAD                                                  \
	(VENDOR_ID_OVERHEAD + VENDOR_SUBCMD_OVERHEAD + VENDOR_DATA_OVERHEAD)

/* Features Enums*/
#define WLAN_FEATURE_INFRA 0x0001 // Basic infrastructure mode support
#define WLAN_FEATURE_INFRA_5G 0x0002 // 5 GHz Band support
#define WLAN_FEATURE_HOTSPOT 0x0004 // GAS/ANQP support
#define WLAN_FEATURE_P2P 0x0008 // Wifi-Direct/P2P
#define WLAN_FEATURE_SOFT_AP 0x0010 // Soft AP support
#define WLAN_FEATURE_GSCAN 0x0020 // Google-Scan APIsi support
#define WLAN_FEATURE_NAN 0x0040 // Neighbor Awareness Networking (NAN)
#define WLAN_FEATURE_D2D_RTT 0x0080 // Device-to-device RTT support
#define WLAN_FEATURE_D2AP_RTT 0x0100 // Device-to-AP RTT support
#define WLAN_FEATURE_BATCH_SCAN 0x0200 // Batched Scan (legacy) support
#define WLAN_FEATURE_PNO 0x0400 // Preferred network offload support
#define WLAN_FEATURE_ADDITIONAL_STA 0x0800 // Two STAs support
#define WLAN_FEATURE_TDLS 0x1000 // Tunnel directed link setup (TDLS)
#define WLAN_FEATURE_TDLS_OFFCHANNEL 0x2000 // TDLS off channel support
#define WLAN_FEATURE_EPR 0x4000 // Enhanced power reporting support
#define WLAN_FEATURE_AP_STA 0x8000 // AP STA Concurrency support
#define WLAN_FEATURE_LINK_LAYER_STATS                                          \
	0x10000 // Link layer stats collection support
#define WLAN_FEATURE_LOGGER 0x20000 // WiFi Logger support
#define WLAN_FEATURE_HAL_EPNO 0x40000 // WiFi enhanced PNO support
#define WLAN_FEATURE_RSSI_MONITOR 0x80000 // RSSI Monitor support
#define WLAN_FEATURE_MKEEP_ALIVE 0x100000 // WiFi mkeep_alive support
#define WLAN_FEATURE_CONFIG_NDO 0x200000 // ND offload configure support
#define WLAN_FEATURE_TX_TRANSMIT_POWER                                         \
	0x400000 // Capture Tx transmit power levels
#define WLAN_FEATURE_CONTROL_ROAMING 0x800000 // Enable/Disable firmware roaming
#define WLAN_FEATURE_IE_WHITELIST 0x1000000 // Probe IE white listing support
#define WLAN_FEATURE_SCAN_RAND                                                 \
	0x2000000 // MAC & Probe Sequence Number randomization Support
// Add more features here

#define MAX_CHANNEL_NUM 200

/** Wifi Band */
typedef enum {
	WIFI_BAND_UNSPECIFIED,
	/** 2.4 GHz */
	WIFI_BAND_BG = 1,
	/** 5 GHz without DFS */
	WIFI_BAND_A = 2,
	/** 5 GHz DFS only */
	WIFI_BAND_A_DFS = 4,
	/** 5 GHz with DFS */
	WIFI_BAND_A_WITH_DFS = 6,
	/** 2.4 GHz + 5 GHz; no DFS */
	WIFI_BAND_ABG = 3,
	/** 2.4 GHz + 5 GHz with DFS */
	WIFI_BAND_ABG_WITH_DFS = 7,

	/** Keep it last */
	WIFI_BAND_LAST,
	WIFI_BAND_MAX = WIFI_BAND_LAST - 1,
} wifi_band;

typedef enum wifi_attr {
	ATTR_FEATURE_SET_INVALID = 0,
	ATTR_SCAN_MAC_OUI_SET = 1,
	ATTR_FEATURE_SET = 2,
	ATTR_NODFS_VALUE = 3,
	ATTR_COUNTRY_CODE = 4,
	ATTR_CHANNELS_BAND = 5,
	ATTR_NUM_CHANNELS = 6,
	ATTR_CHANNEL_LIST = 7,
	ATTR_GET_CONCURRENCY_MATRIX_SET_SIZE_MAX = 8,
	ATTR_GET_CONCURRENCY_MATRIX_SET_SIZE = 9,
	ATTR_GET_CONCURRENCY_MATRIX_SET = 10,
	ATTR_SCAN_BAND_SET = 11,
	ATTR_WIFI_AFTER_LAST,
	ATTR_WIFI_MAX = ATTR_WIFI_AFTER_LAST - 1
} wifi_attr_t;
enum mrvl_wlan_vendor_attr_secure_ranging_ctx {
	MRVL_WLAN_VENDOR_ATTR_SECURE_RANGING_CTX_INVALID = 0,
	MRVL_WLAN_VENDOR_ATTR_SECURE_RANGING_CTX_ACTION = 1,
	MRVL_WLAN_VENDOR_ATTR_SECURE_RANGING_CTX_SRC_ADDR = 2,
	MRVL_WLAN_VENDOR_ATTR_SECURE_RANGING_CTX_PEER_MAC_ADDR = 3,
	MRVL_WLAN_VENDOR_ATTR_SECURE_RANGING_CTX_SHA_TYPE = 4,
	MRVL_WLAN_VENDOR_ATTR_SECURE_RANGING_CTX_TK = 5,
	MRVL_WLAN_VENDOR_ATTR_SECURE_RANGING_CTX_CIPHER = 6,
	MRVL_WLAN_VENDOR_ATTR_SECURE_RANGING_CTX_LTF_KEYSEED = 7,

	/* keep last */
	MRVL_WLAN_VENDOR_ATTR_SECURE_RANGING_CTX_AFTER_LAST,
	MRVL_WLAN_VENDOR_ATTR_SECURE_RANGING_CTX_MAX =
		MRVL_WLAN_VENDOR_ATTR_SECURE_RANGING_CTX_AFTER_LAST - 1,
};
enum mrvl_wlan_vendor_attr_wifi_logger {
	MRVL_WLAN_VENDOR_ATTR_NAME = 10,
};

enum ATTR_FW_RELOAD {
	ATTR_FW_RELOAD_INVALID = 0,
	ATTR_FW_RELOAD_MODE = 1,
	ATTR_FW_RELOAD_AFTER_LAST,
	ATTR_FW_RELOAD_MAX = ATTR_FW_RELOAD_AFTER_LAST - 1,
};

void woal_cfg80211_driver_hang_event(moal_private *priv, t_u8 reload_mode);

enum ATTR_USABLE_CHANNEL {
	ATTR_USABLE_CHANNEL_INVALID = 0,
	ATTR_USABLE_CHANNEL_BAND = 1,
	ATTR_USABLE_CHANNEL_IFACE_MODE = 2,
	ATTR_USABLE_CHANNEL_FILTER = 3,
	ATTR_USABLE_CHANNEL_MAX_SIZE = 4,
	ATTR_USABLE_CHANNEL_SIZE = 5,
	ATTR_USABLE_CHANNEL_LIST = 6,
	ATTR_USABLE_CHANNEL_MAX,
};

/*
 * enum wlan_mac_band - Band information corresponding to the WLAN MAC.
 */
typedef enum {
	/* WLAN MAC Operates in 2.4 GHz Band */
	WLAN_MAC_2_4_BAND = 1 << 0,
	/* WLAN MAC Operates in 5 GHz Band */
	WLAN_MAC_5_0_BAND = 1 << 1,
	/* WLAN MAC Operates in 6 GHz Band */
	WLAN_MAC_6_0_BAND = 1 << 2,
	/* WLAN MAC Operates in 60 GHz Band */
	WLAN_MAC_60_0_BAND = 1 << 3,
} wlan_mac_band;

typedef enum {
	/* Interface operation mode is client. */
	IFACE_MODE_STA = 1 << 0,
	/* Interface operation mode is Hotspot. */
	IFACE_MODE_SOFTAP = 1 << 1,
	/* Interface operation mode is Ad-Hoc network. */
	IFACE_MODE_IBSS = 1 << 2,
	/* Interface operation mode is Wifi Direct Client. */
	IFACE_MODE_P2P_CLIENT = 1 << 3,
	/* Interface operation mode is Wifi Direct Group Owner. */
	IFACE_MODE_P2P_GO = 1 << 4,
	/* Interface operation mode is Aware. */
	IFACE_MODE_NAN = 1 << 5,
	/* Interface operation mode is Mesh network. */
	IFACE_MODE_MESH = 1 << 6,
	/* Interface operation mode is Tunneled Direct Link Setup. */
	IFACE_MODE_TDLS = 1 << 7,
} wifi_interface_mode;

typedef enum {
	/* Filter Wifi channels that should be avoided due to cellular coex
	 * restrictions. Some Wifi channels can have extreme interference
	 * from/to cellular due to short frequency separation with neighboring
	 * cellular channels or when there is harmonic and intermodulation
	 * interference. Channels which only have some performance degradation
	 * (e.g. power back off is sufficient to deal with coexistence issue)
	 * can be included and should not be filtered out.
	 */
	WIFI_USABLE_CHANNEL_FILTER_CELLULAR_COEXISTENCE = 1 << 0,
	/* Filter channels due to concurrency state.
	 * Examples:
	 * - 5GHz SAP operation may be supported in standalone mode, but if
	 *  there is STA connection on 5GHz DFS channel, none of the 5GHz
	 *  channels are usable for SAP if device does not support DFS SAP mode.
	 * - P2P GO may not be supported on indoor channels in EU during
	 *  standalone mode but if there is a STA connection on indoor channel,
	 *  P2P GO may be supported by some vendors on the same STA channel.
	 */
	WIFI_USABLE_CHANNEL_FILTER_CONCURRENCY = 1 << 1,
	/* This Filter queries Wifi channels and bands that are supported for
	 * NAN3.1 Instant communication mode. This filter should only be applied
	 * to NAN interface. If 5G is supported default discovery channel 149/44
	 * is considered, If 5G is not supported then channel 6 has to be
	 * considered. Based on regulatory domain if channel 149 and 44 are
	 * restricted, channel 6 should be considered for instant communication
	 * channel
	 */
	WIFI_USABLE_CHANNEL_FILTER_NAN_INSTANT_MODE = 1 << 2,
} wifi_usable_channel_filter;

/*
 * wifi_usable_channel specifies a channel frequency, bandwidth, and bitmask
 * of modes allowed on the channel.
 */
typedef struct {
	/* Channel frequency in MHz */
	int freq;
	/* Channel operating width (20, 40, 80, 160, 320 etc.) */
	wifi_channel_width_t width;
	/* BIT MASK of BIT(WIFI_INTERFACE_*) represented by
	 * |wifi_interface_mode| Bitmask does not represent concurrency.
	 * Examples:
	 * - If a channel is usable only for STA, then only the
	 * WIFI_INTERFACE_STA bit would be set for that channel.
	 * - If 5GHz SAP is not allowed, then none of the 5GHz channels will
	 * have WIFI_INTERFACE_SOFTAP bit set. Note: TDLS bit is set only if
	 * there is a STA connection. TDLS bit is set on non-STA channels only
	 * if TDLS off channel is supported.
	 */
	u32 iface_mode_mask;
} wifi_usable_channel;

/**vendor event*/
enum vendor_event {
	event_hang = 0,
	event_fw_dump_done = 1,
	event_fw_reset_success = 2,
	event_fw_reset_failure = 3,
	event_fw_reset_start = 4,
	event_rssi_monitor = 0x1501,
	event_rtt_result = 0x07,
	event_cloud_keep_alive = 0x10003,
	event_dfs_radar_detected = 0x10004,
	event_dfs_cac_started = 0x10005,
	event_dfs_cac_finished = 0x10006,
	event_dfs_cac_aborted = 0x10007,
	event_dfs_nop_finished = 0x10008,
	event_wifi_logger_ring_buffer_data = 0x1000b,
	event_wifi_logger_alert,
	event_packet_fate_monitor,
	event_wake_reason_report,
	event_max,
};

/** struct dfs_event */
typedef struct _dfs_event {
	/** Frequency */
	int freq;
	/** HT enable */
	int ht_enabled;
	/** Channel Offset */
	int chan_offset;
	/** Channel width */
	enum nl80211_chan_width chan_width;
	/** Center Frequency 1 */
	int cf1;
	/** Center Frequency 2 */
	int cf2;
} dfs_event;

void woal_cfg80211_dfs_vendor_event(moal_private *priv, int event,
				    struct cfg80211_chan_def *chandef);

enum ATTR_LINK_LAYER_STAT {
	ATTR_LL_STATS_INVALID,
	ATTR_LL_STATS_MPDU_SIZE_THRESHOLD,
	ATTR_LL_STATS_AGGRESSIVE_STATS_GATHERING,
	ATTR_LL_STATS_IFACE,
	ATTR_LL_STATS_NUM_RADIO,
	ATTR_LL_STATS_RADIO,
	ATTR_LL_STATS_CLEAR_REQ_MASK,
	ATTR_LL_STATS_STOP_REQ,
	ATTR_LL_STATS_CLEAR_RSP_MASK,
	ATTR_LL_STATS_STOP_RSP,
	ATTR_LL_STATS_AFTER_LAST,
	ATTR_LL_STATS_MAX = ATTR_LL_STATS_AFTER_LAST - 1,
};

enum ATTR_RSSI_MONITOR {
	ATTR_RSSI_MONITOR_INVALID,
	ATTR_RSSI_MONITOR_CONTROL,
	ATTR_RSSI_MONITOR_MIN_RSSI,
	ATTR_RSSI_MONITOR_MAX_RSSI,
	ATTR_RSSI_MONITOR_CUR_BSSID,
	ATTR_RSSI_MONITOR_CUR_RSSI,
	ATTR_RSSI_MONITOR_AFTER_LAST,
	ATTR_RSSI_MONITOR_MAX = ATTR_RSSI_MONITOR_AFTER_LAST - 1,
};
void woal_cfg80211_rssi_monitor_event(moal_private *priv, t_s16 rssi);

enum ATTR_INTERFACE_VERSION {
	ATTR_INTERFACE_VERSION_INVALID = 0,
	ATTR_VHAL_INTERFACE_VERSION = 1,
	ATTR_DRIVER_INTERFACE_VERSION = 2,
	ATTR_INTERFACE_VERSION_MAX,
};

/**vendor sub command*/
enum vendor_sub_command {
	sub_cmd_set_drvdbg = 0,
	sub_cmd_start_keep_alive = 0x0003,
	sub_cmd_stop_keep_alive = 0x0004,
	sub_cmd_dfs_capability = 0x0005,
	sub_cmd_set_scan_mac_oui = 0x0007,
	sub_cmd_set_scan_band = 0x0008,
	sub_cmd_secure_ranging_ctx = 0x0009,
	sub_cmd_set_packet_filter = 0x0011,
	sub_cmd_get_packet_filter_capability = 0x0012,
	sub_cmd_read_packet_filter_data = 0x0013,
	sub_cmd_nd_offload = 0x0100,
	SUBCMD_SET_GET_SCANCFG = 0x0200,
	SUBCMD_SET_GET_ADDBAPARAMS = 0x0201,
	SUBCMD_SET_GET_CLR_HOSTCMD = 0x0202,
	SUBCMD_RTT_GET_CAPA = 0x1100,
	SUBCMD_RTT_RANGE_REQUEST,
	SUBCMD_RTT_RANGE_CANCEL,
	SUBCMD_RTT_GET_RESPONDER_INFO,
	SUBCMD_RTT_ENABLE_RESPONDER,
	SUBCMD_RTT_DISABLE_RESPONDER,
	SUBCMD_RTT_SET_LCI,
	SUBCMD_RTT_SET_LCR,
	SUBCMD_RTT_GET_CAPA_V3, /* 0x1108 */
	SUBCMD_RTT_RANGE_REQUEST_V3, /* 0x1109 */
	sub_cmd_link_statistic_set = 0x1200,
	sub_cmd_link_statistic_get = 0x1201,
	sub_cmd_link_statistic_clr = 0x1202,
	sub_cmd_get_valid_channels = 0x1009,
	sub_cmd_get_wifi_supp_feature_set = 0x100a,
	sub_cmd_set_country_code = 0x100d,
	sub_cmd_get_fw_version = 0x1404,
	sub_cmd_get_drv_version = 0x1406,
	sub_cmd_start_logging = 0x1400,
	sub_cmd_get_wifi_logger_supp_feature_set,
	sub_cmd_get_ring_buff_data,
	sub_cmd_get_ring_buff_status,
	sub_cmd_get_fw_mem_dump = 0x1405,
	sub_cmd_get_drv_mem_dump = 0x1407,
	sub_cmd_start_packet_fate_monitor = 0x1408,
	sub_cmd_rssi_monitor = 0x1500,
	subcmd_cfr_request = 0x1900,
	subcmd_cfr_cancel,
	subcmd_get_csi_dump_path,
	subcmd_get_csi_config,
	subcmd_get_csi_capa,
	subcmd_set_get_dmcs = 0x1920,
	subcmd_set_get_edmac = 0x1921,
	subcmd_set_get_aggrpriotbl = 0x1922,
	subcmd_set_get_addbareject = 0x1923,
	subcmd_set_get_tx_ampdu_prot_mode = 0x1924,
	subcmd_twt_setup = 0x1925,
	subcmd_twt_teardown = 0x1926,
	subcmd_btwt_ap_config_set = 0x1927,
	subcmd_btwt_ap_config_get = 0x1928,
	// Get Usable channel list
	subcmd_get_usable_channels = 0x1950,
	// Get driver interface version
	subcmd_get_driver_interface_version = 0x1951,
	sub_cmd_max,
};

void woal_register_cfg80211_vendor_command(struct wiphy *wiphy);
int woal_cfg80211_vendor_event(moal_private *priv, int event, t_u8 *data,
			       int len);

enum mrvl_wlan_vendor_attr {
	MRVL_WLAN_VENDOR_ATTR_INVALID = 0,
	/* Used by MRVL_NL80211_VENDOR_SUBCMD_DFS_CAPABILITY */
	MRVL_WLAN_VENDOR_ATTR_DFS = 1,
	MRVL_WLAN_VENDOR_ATTR_AFTER_LAST,

	MRVL_WLAN_VENDOR_ATTR_MAX = MRVL_WLAN_VENDOR_ATTR_AFTER_LAST - 1,
};

typedef enum {
	ATTR_ND_OFFLOAD_INVALID = 0,
	ATTR_ND_OFFLOAD_CONTROL,
	ATTR_ND_OFFLOAD_AFTER_LAST,
	ATTR_ND_OFFLOAD_MAX = ATTR_ND_OFFLOAD_AFTER_LAST - 1,
} ND_OFFLOAD_ATTR;

#define MKEEP_ALIVE_IP_PKT_MAX 256
enum mkeep_alive_attributes {
	MKEEP_ALIVE_ATTRIBUTE_INVALID = 0,
	MKEEP_ALIVE_ATTRIBUTE_ID,
	MKEEP_ALIVE_ATTRIBUTE_ETHER_TYPE,
	MKEEP_ALIVE_ATTRIBUTE_IP_PKT,
	MKEEP_ALIVE_ATTRIBUTE_IP_PKT_LEN,
	MKEEP_ALIVE_ATTRIBUTE_SRC_MAC_ADDR,
	MKEEP_ALIVE_ATTRIBUTE_DST_MAC_ADDR,
	MKEEP_ALIVE_ATTRIBUTE_PERIOD_MSEC,
	MKEEP_ALIVE_ATTRIBUTE_RETRY_INTERVAL,
	MKEEP_ALIVE_ATTRIBUTE_RETRY_CNT,
	MKEEP_ALIVE_ATTRIBUTE_AFTER_LAST,
	MKEEP_ALIVE_ATTRIBUTE_MAX = MKEEP_ALIVE_ATTRIBUTE_AFTER_LAST - 1
};

enum attr_rtt {
	ATTR_RTT_INVALID = 0,
	ATTR_RTT_CAPA,
	ATTR_RTT_TARGET_NUM,
	ATTR_RTT_TARGET_CONFIG,
	ATTR_RTT_TARGET_ADDR,
	ATTR_RTT_RESULT_COMPLETE,
	ATTR_RTT_RESULT_NUM,
	ATTR_RTT_RESULT_FULL,
	ATTR_RTT_CHANNEL_INFO,
	ATTR_RTT_MAX_DUR_SEC,
	ATTR_RTT_PREAMBLE,
	ATTR_RTT_LCI_INFO,
	ATTR_RTT_LCR_INFO,
	ATTR_RTT_CAPA_V3,
	ATTR_RTT_CONFIG_V3, /* v3 range request config (v1(11mc) + 11az) */
	ATTR_RTT_RESULT_V3, /* v3 range result */

	ATTR_RTT_MAX,
};

void woal_rtt_work_handler(struct work_struct *work);
void woal_rtt_ap_result_received(moal_private *priv, t_u8 *data, int len);

mlan_status woal_cfg80211_event_rtt_result(moal_private *priv, t_u8 *data,
					   int len);
mlan_status woal_cfg80211_event_rtt_result_v3(moal_private *priv, t_u8 *data,
					      int len);

#if CFG80211_VERSION_CODE >= KERNEL_VERSION(4, 20, 0)
int woal_cfg80211_start_pmsr(struct wiphy *wiphy, struct wireless_dev *wdev,
			     struct cfg80211_pmsr_request *request);
void woal_cfg80211_abort_pmsr(struct wiphy *wiphy, struct wireless_dev *wdev,
			      struct cfg80211_pmsr_request *request);
int woal_ftm_session_cfg_pmsr(moal_private *priv,
			      struct cfg80211_pmsr_request_peer *peer);
int woal_ftm_az_session_cfg_pmsr(moal_private *priv,
				 struct cfg80211_pmsr_request_peer *peer);
int woal_ftm_session_ctrl_pmsr(moal_private *priv, const t_u8 *peer_mac,
			       t_u32 center_freq, t_u16 action);
int woal_ftm_az_session_ctrl_pmsr(moal_private *priv, const t_u8 *peer_mac,
				  t_u32 center_freq, t_u16 action_in);
#endif /* KERNEL_VERSION(4, 20, 0) */

enum attr_csi {
	ATTR_CSI_INVALID = 0,
	ATTR_CSI_CONFIG,
	ATTR_PEER_MAC_ADDR,
	ATTR_CSI_DUMP_PATH,
	ATTR_CSI_CAPA,
	ATTR_CSI_DUMP_FORMAT,
	ATTR_CSI_AFTER_LAST,
	ATTR_CSI_MAX = ATTR_CSI_AFTER_LAST - 1,
};

/** CSI capability structure */
typedef struct {
	/**Bit mask indicates what BW is supported */
	t_u8 bw_support;
	/** Bit mask indicates what capturing method is supported */
	t_u8 method_support;
	/** Max number of capture peers supported */
	t_u8 max_peer;
} wifi_csi_capabilities;

mlan_status woal_cfg80211_event_csi_dump(moal_private *priv, t_u8 *data,
					 int len);
#endif
#endif /* _MOAL_CFGVENDOR_H_ */
