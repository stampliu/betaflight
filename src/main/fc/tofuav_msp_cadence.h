#pragma once

#include <stdbool.h>
#include <stdint.h>

#define TOFUAV_MSP_SAMPLE_PERIOD_US 10000U
#define TOFUAV_MSP_SAMPLE_LATE_US     500U

typedef struct tofuavMspCadence_s {
    uint32_t nextSampleUs;
    uint32_t sequence;
    bool started;
} tofuavMspCadence_t;

static inline bool tofuavMspCadenceDue(const tofuavMspCadence_t *cadence, uint32_t nowUs)
{
    return !cadence->started || (int32_t)(nowUs - cadence->nextSampleUs) >= 0;
}

static inline bool tofuavMspCadenceTake(tofuavMspCadence_t *cadence, uint32_t sampleUs, uint32_t *sequence)
{
    if (!cadence->started) {
        cadence->nextSampleUs = sampleUs;
        cadence->started = true;
    } else if (!tofuavMspCadenceDue(cadence, sampleUs)) {
        return false;
    }

    const uint32_t elapsedUs = sampleUs - cadence->nextSampleUs;
    const uint32_t skipped = elapsedUs / TOFUAV_MSP_SAMPLE_PERIOD_US;
    const uint32_t currentSequence = cadence->sequence + skipped;
    cadence->nextSampleUs += (skipped + 1U) * TOFUAV_MSP_SAMPLE_PERIOD_US;
    cadence->sequence = currentSequence + 1U;

    // Reserve a sequence even for missed slots. Never bunch up late samples.
    if (elapsedUs - skipped * TOFUAV_MSP_SAMPLE_PERIOD_US > TOFUAV_MSP_SAMPLE_LATE_US) {
        return false;
    }
    *sequence = currentSequence;
    return true;
}
