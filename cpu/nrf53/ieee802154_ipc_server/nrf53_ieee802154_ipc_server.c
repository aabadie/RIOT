/*
 * SPDX-FileCopyrightText: 2026 Inria
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     cpu_nrf53_ieee802154_ipc
 * @{
 *
 * @file
 * @brief       The IEEE 802.15.4 radio and the SubMAC of the network core,
 *              served to the application core
 *
 * @author      Alexandre Abadie <alexandre.abadie@inria.fr>
 *
 * @}
 */

#include <errno.h>
#include <string.h>

#include "iolist.h"
#include "net/netdev.h"
#include "net/netdev/ieee802154.h"
#include "net/netdev/ieee802154_submac.h"
#include "nrf53_ieee802154_ipc.h"
#include "nrf53_ipc.h"
#include "nrf802154.h"
#include "thread.h"
#include "thread_flags.h"

#define ENABLE_DEBUG        0
#include "debug.h"

#define FLAG_ISR            (0x1U)
#define FLAG_MSG            (0x2U)
/* tries of a send to a full ring buffer, a yield between two */
#define SEND_TRIES          (1000U)

static netdev_ieee802154_submac_t _netdev;
static thread_t *_thread;
static uint8_t _msg[NRF53_IEEE802154_IPC_MSG_LEN_MAX];

static void _ipc_send(const void *head, size_t head_len, const void *data, size_t len)
{
    for (unsigned i = 0; i < SEND_TRIES; i++) {
        if (nrf53_ipc_send2(head, head_len, data, len) != -ENOSPC) {
            return;
        }
        thread_yield();
    }
    DEBUG("[nrf53_ieee802154_ipc_server] the application core reads nothing\n");
}

static void _send_result(uint8_t type, int32_t res, const void *data, size_t len)
{
    uint8_t head[1 + sizeof(int32_t)] = { type };

    memcpy(&head[1], &res, sizeof(res));
    _ipc_send(head, sizeof(head), data, len);
}

static void _ipc_cb(void *arg)
{
    (void)arg;
    thread_flags_set(_thread, FLAG_MSG);
}

static void _event_cb(netdev_t *netdev, netdev_event_t event)
{
    switch (event) {
    case NETDEV_EVENT_ISR:
        /* in interrupt context */
        thread_flags_set(_thread, FLAG_ISR);
        break;
    case NETDEV_EVENT_RX_COMPLETE: {
        /* the SubMAC keeps the frame only during this callback */
        netdev_ieee802154_rx_info_t info = { 0 };
        uint8_t frame[IEEE802154_FRAME_LEN_MAX];
        int len = netdev->driver->recv(netdev, frame, sizeof(frame), &info);
        if (len > 0) {
            uint8_t head[1 + sizeof(int16_t) + 1] = { NRF53_IEEE802154_IPC_RX };
            memcpy(&head[1], &info.rssi, sizeof(info.rssi));
            head[3] = info.lqi;
            _ipc_send(head, sizeof(head), frame, len);
        }
        break;
    }
    case NETDEV_EVENT_TX_COMPLETE:
        _send_result(NRF53_IEEE802154_IPC_TX_DONE,
                     netdev->driver->confirm_send(netdev, NULL), NULL, 0);
        break;
    default:
        break;
    }
}

static void _handle(netdev_t *netdev, const uint8_t *msg, size_t len)
{
    uint16_t opt;

    switch (msg[0]) {
    case NRF53_IEEE802154_IPC_SEND: {
        iolist_t iol = { .iol_base = (void *)&msg[1], .iol_len = len - 1 };
        int res = netdev->driver->send(netdev, &iol);
        if (res < 0) {
            /* no TX_COMPLETE will come */
            _send_result(NRF53_IEEE802154_IPC_TX_DONE, res, NULL, 0);
        }
        break;
    }
    case NRF53_IEEE802154_IPC_GET: {
        uint16_t max_len;
        uint8_t value[NRF53_IEEE802154_IPC_OPT_LEN_MAX];
        if (len != 5) {
            _send_result(NRF53_IEEE802154_IPC_REPLY, -EINVAL, NULL, 0);
            break;
        }
        memcpy(&opt, &msg[1], sizeof(opt));
        memcpy(&max_len, &msg[3], sizeof(max_len));
        if (max_len > sizeof(value)) {
            max_len = sizeof(value);
        }
        int res = netdev->driver->get(netdev, opt, value, max_len);
        _send_result(NRF53_IEEE802154_IPC_REPLY, res, value, (res > 0) ? res : 0);
        break;
    }
    case NRF53_IEEE802154_IPC_SET: {
        if (len < 3) {
            _send_result(NRF53_IEEE802154_IPC_REPLY, -EINVAL, NULL, 0);
            break;
        }
        memcpy(&opt, &msg[1], sizeof(opt));
        int res = netdev->driver->set(netdev, opt, &msg[3], len - 3);
        _send_result(NRF53_IEEE802154_IPC_REPLY, res, NULL, 0);
        break;
    }
    default:
        DEBUG("[nrf53_ieee802154_ipc_server] unexpected message 0x%02x\n", msg[0]);
        break;
    }
}

void nrf53_ieee802154_ipc_server_run(void)
{
    netdev_t *netdev = &_netdev.dev.netdev;

    _thread = thread_get_active();

    nrf802154_init();
    netdev_ieee802154_submac_init(&_netdev);
    nrf802154_hal_setup(&_netdev.submac.dev);
    netdev->event_callback = _event_cb;
    if (netdev->driver->init(netdev) < 0) {
        DEBUG("[nrf53_ieee802154_ipc_server] radio init failed\n");
        return;
    }
    nrf53_ipc_init(_ipc_cb, NULL);

    while (1) {
        thread_flags_t flags = thread_flags_wait_any(FLAG_ISR | FLAG_MSG);
        if (flags & FLAG_ISR) {
            netdev->driver->isr(netdev);
        }
        if (flags & FLAG_MSG) {
            ssize_t len;
            while ((len = nrf53_ipc_recv(_msg, sizeof(_msg))) != 0) {
                if (len < 0) {
                    nrf53_ipc_skip();
                    continue;
                }
                _handle(netdev, _msg, len);
                /* the radio interrupts between two messages */
                if (thread_flags_clear(FLAG_ISR)) {
                    netdev->driver->isr(netdev);
                }
            }
        }
    }
}
