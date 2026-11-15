/*
 * SPDX-FileCopyrightText: 2026 Inria
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     cpu_nrf53_ipc
 * @{
 *
 * @file
 * @brief       Random bytes of the network core for the hwrng of the
 *              application core
 *
 * The random bytes come from the RNG peripheral, or from the pool of the
 * NimBLE controller when it runs: it drives the RNG itself.
 *
 * @author      Alexandre Abadie <alexandre.abadie@inria.fr>
 *
 * @}
 */

#include "auto_init_utils.h"
#include "auto_init_priorities.h"
#include "cpu.h"
#include "event.h"
#include "event/thread.h"
#include "modules.h"
#include "nrf53_ipc_shm.h"

#if IS_USED(MODULE_NIMBLE_CONTROLLER)
#include "controller/ble_ll.h"
#else
#include "periph/hwrng.h"
#endif

#define IPC             NRF_IPC_NS
#define RNG_MASK        (NRF53_IPC_RNG_LEN - 1)

/* after NimBLE, whose random pool serves the bytes when it runs: a literal,
 * the priority names a section */
#define AUTO_INIT_PRIO_MOD_NRF53_IPC_RNG    1321
static_assert(AUTO_INIT_PRIO_MOD_NRF53_IPC_RNG > AUTO_INIT_PRIO_MOD_NIMBLE,
              "the random bytes are served after the init of NimBLE");

static event_t _fill_ev;

/* in the event thread: fill the pool */
static void _fill(event_t *ev)
{
    (void)ev;
    nrf53_ipc_rng_t *rng = NRF53_IPC_RNG;
    uint32_t wr = rng->wr;
    uint32_t free = NRF53_IPC_RNG_LEN - (wr - rng->rd);

    if (free) {
        uint8_t bytes[NRF53_IPC_RNG_LEN];
#if IS_USED(MODULE_NIMBLE_CONTROLLER)
        ble_ll_rand_data_get(bytes, free);
#else
        hwrng_read(bytes, free);
#endif
        for (unsigned i = 0; i < free; i++) {
            rng->buf[(wr + i) & RNG_MASK] = bytes[i];
        }
        /* the bytes before the index that shows them */
        __DMB();
        rng->wr = wr + free;
    }
    IPC->TASKS_SEND[NRF53_IPC_CHANNEL_RNG_FILL] = 1;
}

void nrf53_ipc_rng_isr(void)
{
    if (IPC->EVENTS_RECEIVE[NRF53_IPC_CHANNEL_RNG_REQ]) {
        IPC->EVENTS_RECEIVE[NRF53_IPC_CHANNEL_RNG_REQ] = 0;
        event_post(EVENT_PRIO_MEDIUM, &_fill_ev);
    }
}

static void nrf53_ipc_rng_server_init(void)
{
    _fill_ev.handler = _fill;
    IPC->SEND_CNF[NRF53_IPC_CHANNEL_RNG_FILL] = 1UL << NRF53_IPC_CHANNEL_RNG_FILL;
    IPC->RECEIVE_CNF[NRF53_IPC_CHANNEL_RNG_REQ] = 1UL << NRF53_IPC_CHANNEL_RNG_REQ;
    IPC->INTENSET = 1UL << NRF53_IPC_CHANNEL_RNG_REQ;
    NVIC_EnableIRQ(IPC_IRQn);
    NRF53_IPC_RNG->ready = 1;
    /* a request of the application core may predate this init */
    event_post(EVENT_PRIO_MEDIUM, &_fill_ev);
}

AUTO_INIT(nrf53_ipc_rng_server_init, AUTO_INIT_PRIO_MOD_NRF53_IPC_RNG);
