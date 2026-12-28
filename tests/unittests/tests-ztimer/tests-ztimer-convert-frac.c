/*
 * SPDX-FileCopyrightText: 2026 Inria
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @{
 *
 * @file
 * @brief       Unittests for ztimer_convert_frac
 *
 * @author      Alexandre Abadie <alexandre.abadie@inria.fr>
 */

#include "ztimer.h"
#include "ztimer/mock.h"
#include "ztimer/convert_frac.h"

#include "embUnit/embUnit.h"

#include "tests-ztimer.h"

static void _set_cb(void *arg)
{
    int *val = arg;
    *val = 1;
}

/**
 * @brief   Check that the timers never fire early on top of a slower clock
 *
 * A tick of the 32768 Hz clock is 30.5 ticks of the 1 MHz one.
 */
static void test_ztimer_convert_frac_set_speedup(void)
{
    ztimer_mock_t zmock;
    ztimer_convert_frac_t zc;
    ztimer_clock_t *z = &zc.super.super;
    int fired = 0;
    ztimer_t t = { .callback = _set_cb, .arg = &fired };

    ztimer_mock_init(&zmock, 32);
    ztimer_convert_frac_init(&zc, &zmock.super, 1000000, 32768);
    ztimer_acquire(z);

    for (uint32_t offset = 1; offset <= 1000; offset++) {
        uint32_t start = ztimer_now(z);

        fired = 0;
        ztimer_set(z, &t, offset);
        while (!fired) {
            ztimer_mock_advance(&zmock, 1);
        }
        TEST_ASSERT(ztimer_now(z) - start >= offset);
    }

    ztimer_release(z);
}

Test *tests_ztimer_convert_frac_tests(void)
{
    EMB_UNIT_TESTFIXTURES(fixtures) {
        new_TestFixture(test_ztimer_convert_frac_set_speedup),
    };

    EMB_UNIT_TESTCALLER(ztimer_tests, NULL, NULL, fixtures);

    return (Test *)&ztimer_tests;
}

/** @} */
