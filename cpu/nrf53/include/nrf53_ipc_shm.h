/*
 * SPDX-FileCopyrightText: 2026 Inria
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup     cpu_nrf53_ipc
 * @{
 *
 * @file
 * @brief       Layout of the RAM shared by the cores of the nRF5340, internal
 *              to @ref cpu_nrf53_ipc
 *
 * @author      Alexandre Abadie <alexandre.abadie@inria.fr>
 */

#include <stdint.h>

#include "nrf53_ipc.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief   Value of nrf53_ipc_shm_t::magic once the application core
 *          initialized the shared RAM
 */
#define NRF53_IPC_MAGIC             (0x52494f54U)

/**
 * @name    IPC channels
 * @{
 */
#define NRF53_IPC_CHANNEL_TO_NET    (0U)    /**< new messages for the network core */
#define NRF53_IPC_CHANNEL_TO_APP    (1U)    /**< new messages for the application core */
#define NRF53_IPC_CHANNEL_RNG_REQ   (2U)    /**< the application core needs random bytes */
#define NRF53_IPC_CHANNEL_RNG_FILL  (3U)    /**< new random bytes for the application core */
/** @} */

/**
 * @brief   A ring buffer, one writer and one reader
 *
 * The indices run freely, the position in the buffer is the index modulo
 * its length.
 */
typedef struct {
    volatile uint32_t wr;               /**< write index, moved by the writer */
    volatile uint32_t rd;               /**< read index, moved by the reader */
    uint8_t buf[NRF53_IPC_RING_LEN];    /**< messages */
} nrf53_ipc_ring_t;

/**
 * @brief   Size of the pool of random bytes, a power of 2
 */
#define NRF53_IPC_RNG_LEN           (64U)

/**
 * @brief   Random bytes of the network core for the application core, which
 *          has no RNG: the network core writes them, the application core
 *          reads them
 */
typedef struct {
    volatile uint32_t ready;            /**< the network core serves random bytes */
    volatile uint32_t wr;               /**< write index, moved by the network core */
    volatile uint32_t rd;               /**< read index, moved by the application core */
    uint8_t buf[NRF53_IPC_RNG_LEN];     /**< random bytes */
} nrf53_ipc_rng_t;

/**
 * @brief   The shared RAM
 */
typedef struct {
    volatile uint32_t magic;            /**< @ref NRF53_IPC_MAGIC once initialized */
    volatile uint32_t app_ready;        /**< the application core runs nrf53_ipc */
    volatile uint32_t net_ready;        /**< the network core runs nrf53_ipc */
    nrf53_ipc_ring_t to_net;            /**< from the application core */
    nrf53_ipc_ring_t to_app;            /**< from the network core */
    nrf53_ipc_rng_t rng;                /**< random bytes for the application core */
} nrf53_ipc_shm_t;

/**
 * @brief   Initialize the shared RAM, by the application core while the
 *          network core is off
 */
static inline void nrf53_ipc_shm_init(void)
{
    nrf53_ipc_shm_t *shm = (nrf53_ipc_shm_t *)NRF53_IPC_SHM_ADDR;

    shm->magic = 0;
    shm->app_ready = 0;
    shm->net_ready = 0;
    shm->to_net.wr = 0;
    shm->to_net.rd = 0;
    shm->to_app.wr = 0;
    shm->to_app.rd = 0;
    shm->rng.ready = 0;
    shm->rng.wr = 0;
    shm->rng.rd = 0;
    __DMB();
    shm->magic = NRF53_IPC_MAGIC;
    __DMB();
}

/**
 * @brief   The pool of random bytes, in the shared RAM
 */
#define NRF53_IPC_RNG   (&((nrf53_ipc_shm_t *)NRF53_IPC_SHM_ADDR)->rng)

/**
 * @brief   Handle the RNG channel of the IPC interrupt: new random bytes on the
 *          application core, a request on the network core
 */
void nrf53_ipc_rng_isr(void);

#ifdef __cplusplus
}
#endif

/** @} */
