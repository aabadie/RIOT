/*
 * SPDX-FileCopyrightText: 2026 Inria
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     sys_auto_init_gnrc_netif
 * @{
 *
 * @file
 * @brief       Auto initialization of the IEEE 802.15.4 radio of the nRF5340
 *              network core, on the application core
 *
 * @author      Alexandre Abadie <alexandre.abadie@inria.fr>
 */

#include "log.h"
#include "net/gnrc/netif/ieee802154.h"
#include "include/init_devs.h"
#include "nrf53_ieee802154_ipc.h"

#ifndef NRF53_IEEE802154_IPC_MAC_STACKSIZE
#define NRF53_IEEE802154_IPC_MAC_STACKSIZE  (IEEE802154_STACKSIZE_DEFAULT)
#endif
#ifndef NRF53_IEEE802154_IPC_MAC_PRIO
#define NRF53_IEEE802154_IPC_MAC_PRIO       (GNRC_NETIF_PRIO)
#endif

static char _stack[NRF53_IEEE802154_IPC_MAC_STACKSIZE];
static gnrc_netif_t _netif;
static nrf53_ieee802154_ipc_t _dev;

void auto_init_nrf53_ieee802154_ipc(void)
{
    LOG_DEBUG("[auto_init_netif] initializing nrf53_ieee802154_ipc\n");
    nrf53_ieee802154_ipc_setup(&_dev);
    netdev_register(&_dev.dev.netdev, NETDEV_NRF53_IEEE802154_IPC, 0);
    gnrc_netif_ieee802154_create(&_netif, _stack, NRF53_IEEE802154_IPC_MAC_STACKSIZE,
                                 NRF53_IEEE802154_IPC_MAC_PRIO, "nrf802154",
                                 &_dev.dev.netdev);
}
/** @} */
