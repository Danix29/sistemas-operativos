/* Welch's t-test over two classes of timing samples (dudect methodology). */
#ifndef LAB_STATS_H
#define LAB_STATS_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    double mean0, mean1; /* per-class mean after cropping */
    double t;            /* Welch's t, class 0 minus class 1 */
    size_t kept0, kept1; /* samples that survived cropping */
} timing_result;

/* Discards samples above the keep_quantile of the pooled distribution
 * (preemptions, interrupts), then compares classes 0 and 1.
 * Returns 0 on success, -1 on invalid input, allocation failure or fewer than
 * two surviving samples in a class. */
int timing_analyze(const uint64_t *ticks, const uint8_t *classes, size_t n,
                   double keep_quantile, timing_result *out);

#endif
