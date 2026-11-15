/*
 * SPDX-FileCopyrightText: 2026 Inria
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     examples
 * @{
 *
 * @file
 * @brief       The RNG of the nRF5340 network core, for the hwrng of the
 *              application core
 *
 * @author      Alexandre Abadie <alexandre.abadie@inria.fr>
 *
 * @}
 */

#include <stdio.h>

int main(void)
{
    /* nrf53_ipc serves the random bytes from the event thread */
    puts("RNG of the network core, for the application core");
    return 0;
}
