#include "fall_detect.h"

#define SAMPLE_MS 10U
#define FREE_FALL_THR_MG 400U
#define FREE_FALL_SAMPLES (80U / SAMPLE_MS)
#define IMPACT_WINDOW_SAMPLES (500U / SAMPLE_MS)
#define SETTLE_SAMPLES (500U / SAMPLE_MS) /* the impact itself must not count as movement */
#define STILL_SAMPLES (1000U / SAMPLE_MS)
#define STILL_MAX_VARIANCE_MG2 10000U /* standard deviation of 100 mg */

static void enter(fall_detect_t *fd, fd_phase_t phase)
{
    fd->phase = phase;
    fd->count = 0U;
}

static bool is_still(const fall_detect_t *fd)
{
    /* variance = (n * sum(x^2) - sum(x)^2) / n^2 */
    const uint64_t n = STILL_SAMPLES;
    const uint64_t scaled = (n * fd->sum_sq) - ((uint64_t)fd->sum * fd->sum);

    return scaled < (STILL_MAX_VARIANCE_MG2 * n * n);
}

bool fall_detect_update(fall_detect_t *fd, uint32_t mag_mg, uint32_t impact_thr_mg)
{
    bool fall = false;

    if ((fd->phase == FD_FREE_FALL) && (mag_mg >= FREE_FALL_THR_MG)) {
        enter(fd, FD_IMPACT); /* this sample may already be the impact */
    }
    fd->count++;

    switch (fd->phase) {
    case FD_WAIT:
        if (mag_mg >= FREE_FALL_THR_MG) {
            fd->count = 0U;
        } else if (fd->count >= FREE_FALL_SAMPLES) {
            enter(fd, FD_FREE_FALL);
        } else {
            /* not long enough yet */
        }
        break;
    case FD_IMPACT:
        if (mag_mg > impact_thr_mg) {
            fd->peak_mg = mag_mg;
            enter(fd, FD_SETTLE);
        } else if (fd->count >= IMPACT_WINDOW_SAMPLES) {
            enter(fd, FD_WAIT);
        } else {
            /* still inside the window */
        }
        break;
    case FD_SETTLE:
        if (mag_mg > fd->peak_mg) {
            fd->peak_mg = mag_mg;
        }
        if (fd->count >= SETTLE_SAMPLES) {
            fd->sum = 0U;
            fd->sum_sq = 0U;
            enter(fd, FD_STILL);
        }
        break;
    case FD_STILL:
        fd->sum += mag_mg;
        fd->sum_sq += (uint64_t)mag_mg * mag_mg;
        if (fd->count >= STILL_SAMPLES) {
            fall = is_still(fd);
            enter(fd, FD_WAIT);
        }
        break;
    case FD_FREE_FALL:
    default:
        /* falling: wait for |a| to rise again */
        break;
    }
    return fall;
}
