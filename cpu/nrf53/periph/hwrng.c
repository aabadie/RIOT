/*
 * SPDX-FileCopyrightText: 2026 Inria
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     cpu_nrf53
 * @ingroup     drivers_periph_hwrng
 * @{
 *
 * @file
 * @brief       The hwrng of the application core of the nRF5340: the RNG of
 *              the network core
 *
 * The application core has no RNG. The network core keeps a pool of random
 * bytes in the RAM shared by both cores (see @ref cpu_nrf53_ipc) and fills
 * it again when the application core asks over the IPC peripheral. Any
 * RIOT firmware of the network core that uses `nrf53_ipc` serves it.
 *
 * @author      Alexandre Abadie <alexandre.abadie@inria.fr>
 *
 * @}
 */

#include <stdbool.h>
#include <string.h>

#include "cpu.h"
#include "irq.h"
#include "log.h"
#include "mutex.h"
#include "nrf53_ipc_shm.h"
#include "periph/hwrng.h"

#define IPC             NRF_IPC_S
#define RNG_MASK        (NRF53_IPC_RNG_LEN - 1)

static_assert((NRF53_IPC_RNG_LEN & RNG_MASK) == 0, "the pool length is a power of 2");

static mutex_t _lock = MUTEX_INIT;
static mutex_t _filled = MUTEX_INIT_LOCKED;
static bool _warned;

void hwrng_init(void)
{
    IPC->SEND_CNF[NRF53_IPC_CHANNEL_RNG_REQ] = 1UL << NRF53_IPC_CHANNEL_RNG_REQ;
    IPC->RECEIVE_CNF[NRF53_IPC_CHANNEL_RNG_FILL] = 1UL << NRF53_IPC_CHANNEL_RNG_FILL;
    IPC->INTENSET = 1UL << NRF53_IPC_CHANNEL_RNG_FILL;
    NVIC_EnableIRQ(IPC_IRQn);
}

void nrf53_ipc_rng_isr(void)
{
    if (IPC->EVENTS_RECEIVE[NRF53_IPC_CHANNEL_RNG_FILL]) {
        IPC->EVENTS_RECEIVE[NRF53_IPC_CHANNEL_RNG_FILL] = 0;
        mutex_unlock(&_filled);
    }
}

void hwrng_read(void *buf, unsigned int num)
{
    nrf53_ipc_rng_t *rng = NRF53_IPC_RNG;
    uint8_t *b = buf;
    bool thread = !irq_is_in() && irq_is_enabled();

    if (thread) {
        mutex_lock(&_lock);
    }
    while (num) {
        uint32_t rd = rng->rd;
        uint32_t avail = rng->wr - rd;

        if (avail == 0) {
            if (!rng->ready && !_warned) {
                _warned = true;
                LOG_WARNING("hwrng: waiting for the network core, does it run RIOT "
                            "with nrf53_ipc?\n");
            }
            IPC->TASKS_SEND[NRF53_IPC_CHANNEL_RNG_REQ] = 1;
            if (thread) {
                mutex_lock(&_filled);
            }
            else {
                while (rng->wr == rd) {}
            }
            continue;
        }
        /* the bytes after the index that shows them */
        __DMB();
        unsigned take = (avail < num) ? avail : num;
        for (unsigned i = 0; i < take; i++) {
            b[i] = rng->buf[(rd + i) & RNG_MASK];
        }
        __DMB();
        rng->rd = rd + take;
        b += take;
        num -= take;
    }
    /* fill the pool again for the next read */
    IPC->TASKS_SEND[NRF53_IPC_CHANNEL_RNG_REQ] = 1;
    if (thread) {
        mutex_unlock(&_lock);
    }
}
