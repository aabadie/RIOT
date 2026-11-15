/*
 * SPDX-FileCopyrightText: 2026 Inria
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup     cpu_nrf53_ieee802154_ipc
 * @{
 *
 * @file
 * @brief       Messages of the IEEE 802.15.4 netdev between the cores of the
 *              nRF5340, internal to @ref cpu_nrf53_ieee802154_ipc
 *
 * Each message of @ref cpu_nrf53_ipc is a type byte, then its fields in
 * little endian:
 *
 * | Type          | From | Fields                                       |
 * |---------------|------|----------------------------------------------|
 * | SEND          | app  | the frame, FCS excluded                      |
 * | GET           | app  | option (u16), longest value (u16)            |
 * | SET           | app  | option (u16), value                          |
 * | RX            | net  | RSSI in dBm (i16), LQI (u8), the frame       |
 * | TX_DONE       | net  | result of confirm_send() (i32)               |
 * | REPLY         | net  | result (i32), value of a GET                 |
 *
 * A GET or a SET waits for its REPLY. RX and TX_DONE come at any time,
 * also between a GET or a SET and its REPLY.
 *
 * @author      Alexandre Abadie <alexandre.abadie@inria.fr>
 */

#include <stdint.h>

#include "net/ieee802154.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @name    Message types
 * @{
 */
#define NRF53_IEEE802154_IPC_SEND       (0x01U) /**< frame to send */
#define NRF53_IEEE802154_IPC_GET        (0x02U) /**< get an option */
#define NRF53_IEEE802154_IPC_SET        (0x03U) /**< set an option */
#define NRF53_IEEE802154_IPC_RX         (0x81U) /**< received frame */
#define NRF53_IEEE802154_IPC_TX_DONE    (0x82U) /**< end of a SEND */
#define NRF53_IEEE802154_IPC_REPLY      (0x83U) /**< answer to a GET or a SET */
/** @} */

/**
 * @brief   Longest value of an option
 */
#define NRF53_IEEE802154_IPC_OPT_LEN_MAX    (32U)

/**
 * @brief   Longest message: a received frame and its header
 */
#define NRF53_IEEE802154_IPC_MSG_LEN_MAX    (1 + 2 + 1 + IEEE802154_FRAME_LEN_MAX)

#ifdef __cplusplus
}
#endif

/** @} */
