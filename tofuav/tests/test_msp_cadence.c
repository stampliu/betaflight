/* Host test of the source cadence helper on the Betaflight real-time path. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "fc/tofuav_msp_cadence.h"

static void test_no_phase_drift(void)
{
    const uint32_t start = 1003;
    const uint32_t delays[] = { 100, 300, 500, 0, 249, 1 };
    tofuavMspCadence_t cadence = { 0 };
    uint32_t sequence;
    assert(tofuavMspCadenceDue(&cadence, start));
    assert(tofuavMspCadenceTake(&cadence, start, &sequence) && sequence == 0);
    for (uint32_t i = 1; i <= 1000; ++i) {
        const uint32_t deadline = start + 10000 * i;
        const uint32_t sample = deadline + delays[i % (sizeof(delays) / sizeof(*delays))];
        assert(!tofuavMspCadenceDue(&cadence, deadline - 1));
        assert(!tofuavMspCadenceTake(&cadence, deadline - 1, &sequence));
        assert(tofuavMspCadenceDue(&cadence, sample));
        assert(tofuavMspCadenceTake(&cadence, sample, &sequence) && sequence == i);
        assert(!tofuavMspCadenceTake(&cadence, sample, &sequence));
    }
}

static void test_missed_slots_are_not_backfilled(void)
{
    tofuavMspCadence_t cadence = { 0 };
    uint32_t sequence = 0;
    assert(tofuavMspCadenceTake(&cadence, 100, &sequence) && sequence == 0);

    /* 501 us late: skip slot 1; do not take another sample near slot 2. */
    assert(!tofuavMspCadenceTake(&cadence, 10601, &sequence) && sequence == 0);
    assert(!tofuavMspCadenceTake(&cadence, 20099, &sequence));
    assert(tofuavMspCadenceTake(&cadence, 20100, &sequence) && sequence == 2);

    /* Miss two complete slots and wake inside the third slot's window. */
    assert(tofuavMspCadenceTake(&cadence, 50400, &sequence) && sequence == 5);
    assert(!tofuavMspCadenceTake(&cadence, 50400, &sequence));
    assert(tofuavMspCadenceTake(&cadence, 60100, &sequence) && sequence == 6);

    /* Miss two whole slots and the sampling window of a third. */
    assert(!tofuavMspCadenceTake(&cadence, 90601, &sequence) && sequence == 6);
    assert(tofuavMspCadenceTake(&cadence, 100100, &sequence) && sequence == 10);
}

static void test_time_and_sequence_rollover(void)
{
    const uint32_t start = UINT32_MAX - 5000U;
    tofuavMspCadence_t cadence = { .sequence = UINT32_MAX - 1U };
    uint32_t sequence;
    assert(tofuavMspCadenceTake(&cadence, start, &sequence) && sequence == UINT32_MAX - 1U);
    assert(!tofuavMspCadenceTake(&cadence, start + 9999U, &sequence));
    assert(tofuavMspCadenceTake(&cadence, start + 10000U, &sequence) && sequence == UINT32_MAX);
    assert(tofuavMspCadenceTake(&cadence, start + 20000U, &sequence) && sequence == 0);
}

int main(void)
{
    test_no_phase_drift();
    test_missed_slots_are_not_backfilled();
    test_time_and_sequence_rollover();
    puts("10 ms cadence: fixed phase, late/missed slots, and rollover passed");
    return 0;
}
