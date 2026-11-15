/*
 * SPDX-FileCopyrightText: 2026 Inria
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     cpu_nrf53_ieee802154_ipc
 * @{
 *
 * @file
 * @brief       IEEE 802.15.4 netdev of the application core, the radio and
 *              the SubMAC being on the network core
 *
 * @author      Alexandre Abadie <alexandre.abadie@inria.fr>
 *
 * @}
 */

#include <assert.h>
#include <errno.h>
#include <string.h>

#include "iolist.h"
#include "net/netdev.h"
#include "net/netdev/ieee802154.h"
#include "nrf53_ieee802154_ipc.h"
#include "nrf53_ipc.h"
#include "thread_flags.h"
#include "ztimer.h"

#define ENABLE_DEBUG        0
#include "debug.h"

/* the netdev thread also waits for THREAD_FLAG_EVENT (0x1) of its event queue:
 * a flag of its own, not to take the flag of an event */
#define FLAG_MSG            (1U << 13)
/* the network core answers in a few tens of us, unless it is not running */
#define REPLY_TIMEOUT_MS    (100U)
#define PEER_TIMEOUT_MS     (1000U)
/* tries of a send to a full ring buffer, a yield between two */
#define SEND_TRIES          (1000U)

static nrf53_ieee802154_ipc_t *_dev;
static uint8_t _msg[NRF53_IEEE802154_IPC_MSG_LEN_MAX];

static const netdev_driver_t _driver;

static int _ipc_send(const void *head, size_t head_len, const void *data, size_t len)
{
    for (unsigned i = 0; i < SEND_TRIES; i++) {
        int res = nrf53_ipc_send2(head, head_len, data, len);
        if (res != -ENOSPC) {
            return res;
        }
        thread_yield();
    }
    return -ENOSPC;
}

/* in interrupt context: new messages of the network core */
static void _ipc_cb(void *arg)
{
    (void)arg;
    thread_t *waiter = _dev->waiter;

    if (waiter) {
        thread_flags_set(waiter, FLAG_MSG);
    }
    else {
        _dev->dev.netdev.event_callback(&_dev->dev.netdev, NETDEV_EVENT_ISR);
    }
}

/* keep a received frame until GNRC reads it */
static void _rx_push(nrf53_ieee802154_ipc_t *dev, const uint8_t *msg, size_t len)
{
    if (len < 4 || len - 4 > IEEE802154_FRAME_LEN_MAX) {
        return;
    }
    if (dev->rx_count == CONFIG_NRF53_IEEE802154_IPC_RX_QUEUE_LEN) {
        DEBUG("[nrf53_ieee802154_ipc] RX queue full, frame dropped\n");
        return;
    }
    unsigned idx = (dev->rx_head + dev->rx_count) % CONFIG_NRF53_IEEE802154_IPC_RX_QUEUE_LEN;
    nrf53_ieee802154_ipc_rx_t *rx = &dev->rx[idx];

    memcpy(&rx->rssi, &msg[1], sizeof(rx->rssi));
    rx->lqi = msg[3];
    rx->len = len - 4;
    memcpy(rx->frame, &msg[4], rx->len);
    dev->rx_count++;
}

/* handle a message other than a REPLY */
static void _handle(nrf53_ieee802154_ipc_t *dev, const uint8_t *msg, size_t len)
{
    switch (msg[0]) {
    case NRF53_IEEE802154_IPC_RX:
        _rx_push(dev, msg, len);
        break;
    case NRF53_IEEE802154_IPC_TX_DONE:
        if (len == 1 + sizeof(int32_t)) {
            int32_t res;
            memcpy(&res, &msg[1], sizeof(res));
            dev->tx_res = res;
            dev->tx_done = true;
            dev->tx_dispatch = true;
        }
        break;
    default:
        DEBUG("[nrf53_ieee802154_ipc] unexpected message 0x%02x\n", msg[0]);
        break;
    }
}

/* a GET or a SET of the network core, with dev->lock taken */
static int _rpc(nrf53_ieee802154_ipc_t *dev, uint8_t type, netopt_t opt,
                const void *value, size_t value_len, void *out, size_t out_len)
{
    uint8_t head[1 + 2 + 2] = { type };
    uint16_t opt16 = opt;
    size_t head_len = 1 + sizeof(opt16);

    memcpy(&head[1], &opt16, sizeof(opt16));
    if (type == NRF53_IEEE802154_IPC_GET) {
        uint16_t max16 = out_len;
        memcpy(&head[3], &max16, sizeof(max16));
        head_len += sizeof(max16);
    }

    dev->waiter = thread_get_active();
    int res = _ipc_send(head, head_len, value, value_len);
    if (res < 0) {
        dev->waiter = NULL;
        return res;
    }

    ztimer_t timeout = { 0 };
    ztimer_set_timeout_flag(ZTIMER_MSEC, &timeout, REPLY_TIMEOUT_MS);
    res = -ETIMEDOUT;
    while (1) {
        ssize_t len = nrf53_ipc_recv(_msg, sizeof(_msg));
        if (len < 0) {
            nrf53_ipc_skip();
            continue;
        }
        if (len == 0) {
            thread_flags_t flags = thread_flags_wait_any(FLAG_MSG | THREAD_FLAG_TIMEOUT);
            if (flags & THREAD_FLAG_TIMEOUT) {
                break;
            }
            continue;
        }
        if (_msg[0] != NRF53_IEEE802154_IPC_REPLY) {
            _handle(dev, _msg, len);
            continue;
        }
        if (len < 1 + (ssize_t)sizeof(int32_t)) {
            res = -EIO;
            break;
        }
        int32_t res32;
        memcpy(&res32, &_msg[1], sizeof(res32));
        res = res32;
        size_t data_len = len - 1 - sizeof(int32_t);
        if (res > 0 && out) {
            if ((size_t)res > out_len || data_len < (size_t)res) {
                res = -EOVERFLOW;
            }
            else {
                memcpy(out, &_msg[1 + sizeof(int32_t)], res);
            }
        }
        break;
    }
    ztimer_remove(ZTIMER_MSEC, &timeout);
    thread_flags_clear(THREAD_FLAG_TIMEOUT);
    dev->waiter = NULL;

    /* the messages that came with the reply wait for the netdev thread */
    if (dev->rx_count || dev->tx_dispatch || nrf53_ipc_peek()) {
        dev->dev.netdev.event_callback(&dev->dev.netdev, NETDEV_EVENT_ISR);
    }
    return res;
}

/* an option of the network core, into the fields of netdev_ieee802154_t */
static void _sync(nrf53_ieee802154_ipc_t *dev, netopt_t opt, size_t len)
{
    uint8_t value[NRF53_IEEE802154_IPC_OPT_LEN_MAX] = { 0 };

    mutex_lock(&dev->lock);
    int res = _rpc(dev, NRF53_IEEE802154_IPC_GET, opt, NULL, 0, value, len);
    mutex_unlock(&dev->lock);
    /* len, not res: the get of NETOPT_CHANNEL gives a uint16_t but returns
     * the size of the uint8_t field it is stored in */
    if (res > 0) {
        netdev_ieee802154_set(&dev->dev, opt, value, len);
    }
}

static int _init(netdev_t *netdev)
{
    nrf53_ieee802154_ipc_t *dev = container_of(netdev, nrf53_ieee802154_ipc_t, dev.netdev);

    nrf53_ipc_init(_ipc_cb, NULL);
    uint32_t start = ztimer_now(ZTIMER_MSEC);
    while (!nrf53_ipc_peer_ready()) {
        if (ztimer_now(ZTIMER_MSEC) - start > PEER_TIMEOUT_MS) {
            DEBUG("[nrf53_ieee802154_ipc] the network core does not answer\n");
            return -ENODEV;
        }
        ztimer_sleep(ZTIMER_MSEC, 1);
    }

    /* the fields of this core: sequence number, upper layer protocol */
    netdev_ieee802154_reset(&dev->dev);
    /* the network core owns the state of the radio, GNRC reads its copy */
    _sync(dev, NETOPT_ADDRESS_LONG, IEEE802154_LONG_ADDRESS_LEN);
    _sync(dev, NETOPT_ADDRESS, IEEE802154_SHORT_ADDRESS_LEN);
    _sync(dev, NETOPT_NID, sizeof(uint16_t));
    _sync(dev, NETOPT_CHANNEL, sizeof(uint16_t));
    _sync(dev, NETOPT_SRC_LEN, sizeof(uint16_t));
    _sync(dev, NETOPT_ACK_REQ, sizeof(netopt_enable_t));

    int16_t txpower;
    mutex_lock(&dev->lock);
    if (_rpc(dev, NRF53_IEEE802154_IPC_GET, NETOPT_TX_POWER, NULL, 0,
             &txpower, sizeof(txpower)) == sizeof(txpower)) {
        dev->dev.txpower = txpower;
    }
    mutex_unlock(&dev->lock);

    netdev->event_callback(netdev, NETDEV_EVENT_LINK_UP);
    return 0;
}

static int _send(netdev_t *netdev, const iolist_t *iolist)
{
    nrf53_ieee802154_ipc_t *dev = container_of(netdev, nrf53_ieee802154_ipc_t, dev.netdev);
    uint8_t frame[IEEE802154_FRAME_LEN_MAX - IEEE802154_FCS_LEN];
    size_t len = iolist_size(iolist);

    if (len > sizeof(frame)) {
        return -EMSGSIZE;
    }
    iolist_to_buffer(iolist, frame, sizeof(frame));

    static const uint8_t type = NRF53_IEEE802154_IPC_SEND;
    dev->tx_done = false;
    int res = _ipc_send(&type, 1, frame, len);
    return (res < 0) ? -EBUSY : 0;
}

static int _confirm_send(netdev_t *netdev, void *info)
{
    (void)info;
    nrf53_ieee802154_ipc_t *dev = container_of(netdev, nrf53_ieee802154_ipc_t, dev.netdev);

    if (!dev->tx_done) {
        return -EAGAIN;
    }
    dev->tx_done = false;
    return dev->tx_res;
}

static int _recv(netdev_t *netdev, void *buf, size_t len, void *info)
{
    nrf53_ieee802154_ipc_t *dev = container_of(netdev, nrf53_ieee802154_ipc_t, dev.netdev);

    if (dev->rx_count == 0) {
        return 0;
    }
    nrf53_ieee802154_ipc_rx_t *rx = &dev->rx[dev->rx_head];
    int res = rx->len;

    if (buf == NULL && len == 0) {
        return res;
    }
    if (buf) {
        if (len < rx->len) {
            res = -ENOBUFS;
        }
        else {
            memcpy(buf, rx->frame, rx->len);
            if (info) {
                netdev_ieee802154_rx_info_t *rx_info = info;
                rx_info->rssi = rx->rssi;
                rx_info->lqi = rx->lqi;
            }
        }
    }
    /* the frame is read or dropped */
    dev->rx_head = (dev->rx_head + 1) % CONFIG_NRF53_IEEE802154_IPC_RX_QUEUE_LEN;
    dev->rx_count--;
    return res;
}

static void _isr(netdev_t *netdev)
{
    nrf53_ieee802154_ipc_t *dev = container_of(netdev, nrf53_ieee802154_ipc_t, dev.netdev);

    mutex_lock(&dev->lock);
    ssize_t len;
    while ((len = nrf53_ipc_recv(_msg, sizeof(_msg))) != 0) {
        if (len < 0) {
            nrf53_ipc_skip();
            continue;
        }
        _handle(dev, _msg, len);
    }
    mutex_unlock(&dev->lock);

    if (dev->tx_dispatch) {
        dev->tx_dispatch = false;
        netdev->event_callback(netdev, NETDEV_EVENT_TX_COMPLETE);
    }
    while (dev->rx_count) {
        uint8_t count = dev->rx_count;
        netdev->event_callback(netdev, NETDEV_EVENT_RX_COMPLETE);
        if (dev->rx_count == count) {
            /* the upper layer did not read it: drop it */
            _recv(netdev, NULL, 1, NULL);
        }
    }
}

static int _get(netdev_t *netdev, netopt_t opt, void *value, size_t max_len)
{
    nrf53_ieee802154_ipc_t *dev = container_of(netdev, nrf53_ieee802154_ipc_t, dev.netdev);

    switch (opt) {
    case NETOPT_STATS:
    case NETOPT_L2FILTER:
        /* pointers, meaningless on the other core */
        return -ENOTSUP;
    case NETOPT_PROTO:
    case NETOPT_DEVICE_TYPE:
    case NETOPT_ADDRESS:
    case NETOPT_ADDRESS_LONG:
    case NETOPT_ADDR_LEN:
    case NETOPT_SRC_LEN:
    case NETOPT_NID:
    case NETOPT_CHANNEL:
    case NETOPT_ACK_REQ:
        /* the copy of the fields, in step with the network core: GNRC reads
         * some of them for each frame */
        return netdev_ieee802154_get(&dev->dev, opt, value, max_len);
    default:
        break;
    }
    if (max_len > NRF53_IEEE802154_IPC_OPT_LEN_MAX) {
        max_len = NRF53_IEEE802154_IPC_OPT_LEN_MAX;
    }
    mutex_lock(&dev->lock);
    int res = _rpc(dev, NRF53_IEEE802154_IPC_GET, opt, NULL, 0, value, max_len);
    mutex_unlock(&dev->lock);
    return res;
}

static int _set(netdev_t *netdev, netopt_t opt, const void *value, size_t value_len)
{
    nrf53_ieee802154_ipc_t *dev = container_of(netdev, nrf53_ieee802154_ipc_t, dev.netdev);

    switch (opt) {
    case NETOPT_L2FILTER:
    case NETOPT_L2FILTER_RM:
        return -ENOTSUP;
    case NETOPT_PROTO:
        /* the upper layer of GNRC, which runs on this core only */
        return netdev_ieee802154_set(&dev->dev, opt, value, value_len);
    default:
        break;
    }
    if (value_len > NRF53_IEEE802154_IPC_OPT_LEN_MAX) {
        return -EOVERFLOW;
    }
    mutex_lock(&dev->lock);
    int res = _rpc(dev, NRF53_IEEE802154_IPC_SET, opt, value, value_len, NULL, 0);
    mutex_unlock(&dev->lock);
    if (res >= 0) {
        /* keep the copy of GNRC in step */
        netdev_ieee802154_set(&dev->dev, opt, value, value_len);
        if (opt == NETOPT_TX_POWER && value_len == sizeof(int16_t)) {
            memcpy(&dev->dev.txpower, value, sizeof(int16_t));
        }
    }
    return res;
}

void nrf53_ieee802154_ipc_setup(nrf53_ieee802154_ipc_t *dev)
{
    memset(dev, 0, sizeof(*dev));
    mutex_init(&dev->lock);
    dev->dev.netdev.driver = &_driver;
    _dev = dev;
}

static const netdev_driver_t _driver = {
    .init = _init,
    .send = _send,
    .confirm_send = _confirm_send,
    .recv = _recv,
    .isr = _isr,
    .get = _get,
    .set = _set,
};
