/*
 * SPDX-FileCopyrightText: 2026 Inria
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @defgroup    cpu_nrf53_ieee802154_ipc nRF53 IEEE 802.15.4 over the cores
 * @ingroup     cpu_nrf53
 * @brief       The IEEE 802.15.4 radio of the network core, as a netdev of the
 *              application core
 *
 * The network core runs the radio driver (@ref drivers_nrf5x_802154) and the
 * SubMAC: acknowledgements, retransmissions and CSMA-CA stay next to the
 * radio. The application core gets a @ref netdev_ieee802154_t that sends
 * and receives the frames and gets and sets the options over
 * @ref cpu_nrf53_ipc, so GNRC and the application run on the application
 * core, like the NimBLE host.
 *
 * - On the application core, the `nrf53_ieee802154_ipc` module is the netdev,
 *   GNRC creates its interface automatically.
 * - On the network core, the `nrf53_ieee802154_ipc_server` module serves it,
 *   see `examples/networking/misc/nrf53_ieee802154_netcore`.
 *
 * NimBLE uses @ref cpu_nrf53_ipc too: an application uses one or the other.
 *
 * @{
 *
 * @file
 *
 * @author      Alexandre Abadie <alexandre.abadie@inria.fr>
 */

#include <stdint.h>

#include "mutex.h"
#include "net/netdev/ieee802154.h"
#include "nrf53_ieee802154_ipc_proto.h"
#include "thread.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief   Frames received while the netdev waits for a reply
 */
#ifndef CONFIG_NRF53_IEEE802154_IPC_RX_QUEUE_LEN
#define CONFIG_NRF53_IEEE802154_IPC_RX_QUEUE_LEN    (4U)
#endif

/**
 * @brief   A received frame
 */
typedef struct {
    int16_t rssi;                               /**< RSSI in dBm */
    uint8_t lqi;                                /**< LQI */
    uint8_t len;                                /**< frame length */
    uint8_t frame[IEEE802154_FRAME_LEN_MAX];    /**< frame, FCS excluded */
} nrf53_ieee802154_ipc_rx_t;

/**
 * @brief   The netdev of the application core
 */
typedef struct {
    netdev_ieee802154_t dev;                    /**< IEEE 802.15.4 netdev */
    mutex_t lock;                               /**< one reader of the messages */
    thread_t *waiter;                           /**< thread waiting for a reply */
    int tx_res;                                 /**< result of the last SEND */
    bool tx_done;                               /**< result of the last SEND known */
    bool tx_dispatch;                           /**< TX_COMPLETE to dispatch */
    uint8_t rx_head;                            /**< first frame of the queue */
    uint8_t rx_count;                           /**< frames in the queue */
    /** frames received, in order */
    nrf53_ieee802154_ipc_rx_t rx[CONFIG_NRF53_IEEE802154_IPC_RX_QUEUE_LEN];
} nrf53_ieee802154_ipc_t;

/**
 * @brief   Prepare the netdev of the application core, before its init
 *
 * @param[out] dev  device descriptor
 */
void nrf53_ieee802154_ipc_setup(nrf53_ieee802154_ipc_t *dev);

/**
 * @brief   Serve the radio to the application core, on the network core
 *
 * Initializes the radio and handles the messages of the application core,
 * never returns.
 */
void nrf53_ieee802154_ipc_server_run(void);

#ifdef __cplusplus
}
#endif

/** @} */
