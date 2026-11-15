/*
 * SPDX-FileCopyrightText: 2026 Inria
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     examples
 * @{
 *
 * @file
 * @brief       The IEEE 802.15.4 radio of the nRF5340 network core, served to
 *              the network stack of the application core
 *
 * @author      Alexandre Abadie <alexandre.abadie@inria.fr>
 *
 * @}
 */

#include <stdio.h>

#include "nrf53_ieee802154_ipc.h"

int main(void)
{
    puts("IEEE 802.15.4 radio, the network stack is on the application core");
    nrf53_ieee802154_ipc_server_run();
    puts("radio init failed");
    return 1;
}
