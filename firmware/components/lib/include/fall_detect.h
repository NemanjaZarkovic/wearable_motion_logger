#ifndef FALL_DETECT_H
#define FALL_DETECT_H

/*
 * Three-phase fall detector: free fall, then impact, then lying still.
 * Feed it the acceleration magnitude |a| at a fixed 100 Hz.
 *
 * 1. Free fall: |a| < 400 mg for at least 80 ms.
 * 2. Impact: |a| > threshold within 500 ms after the free fall ends.
 * 3. Stillness: after 500 ms to settle, |a| barely varies for 1000 ms.
 *
 * A phase that fails sends the detector back to waiting for free fall.
 * Pure C, no ESP-IDF or HAL dependencies.
 */

#include <stdbool.h>
#include <stdint.h>

typedef enum { FD_WAIT = 0, FD_FREE_FALL, FD_IMPACT, FD_SETTLE, FD_STILL } fd_phase_t;

/* Zero-initialise before use, and again after a gap in the samples. */
typedef struct {
    fd_phase_t phase;
    uint32_t count;   /* samples in the current phase */
    uint32_t peak_mg; /* highest |a| of the impact; valid when a fall is reported */
    uint32_t sum;
    uint64_t sum_sq;
} fall_detect_t;

/**
 * Process one sample.
 * @param fd            detector state
 * @param mag_mg        acceleration magnitude in mg
 * @param impact_thr_mg impact threshold in mg
 * @return true once per fall, about 1.5 s after the impact
 */
bool fall_detect_update(fall_detect_t *fd, uint32_t mag_mg, uint32_t impact_thr_mg);

#endif /* FALL_DETECT_H */
