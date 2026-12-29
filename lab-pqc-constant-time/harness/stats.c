#include "stats.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    size_t n;
    double mean;
    double m2;
} welford;

static void welford_add(welford *w, double x)
{
    double delta = x - w->mean;

    w->n++;
    w->mean += delta / (double)w->n;
    w->m2 += delta * (x - w->mean);
}

static double welch_t(const welford *a, const welford *b)
{
    double diff = a->mean - b->mean;
    double var_a = a->m2 / (double)(a->n - 1);
    double var_b = b->m2 / (double)(b->n - 1);
    double err = sqrt(var_a / (double)a->n + var_b / (double)b->n);

    if (err > 0.0) {
        return diff / err;
    }
    /* No variance at all: any difference in means is a perfect distinguisher. */
    return diff == 0.0 ? 0.0 : copysign(INFINITY, diff);
}

static int compare_u64(const void *a, const void *b)
{
    uint64_t x = *(const uint64_t *)a;
    uint64_t y = *(const uint64_t *)b;

    return (x > y) - (x < y);
}

/* O(n log n): one sort to find the cropping threshold. */
static int crop_threshold(const uint64_t *ticks, size_t n, double quantile,
                          uint64_t *cap)
{
    uint64_t *sorted = malloc(n * sizeof(*sorted));

    if (sorted == NULL) {
        return -1;
    }
    memcpy(sorted, ticks, n * sizeof(*sorted));
    qsort(sorted, n, sizeof(*sorted), compare_u64);
    *cap = sorted[(size_t)(quantile * (double)(n - 1))];
    free(sorted);
    return 0;
}

int timing_analyze(const uint64_t *ticks, const uint8_t *classes, size_t n,
                   double keep_quantile, timing_result *out)
{
    welford w[2] = {{0, 0.0, 0.0}, {0, 0.0, 0.0}};
    uint64_t cap;

    if (ticks == NULL || classes == NULL || out == NULL || n == 0 ||
        n > SIZE_MAX / sizeof(*ticks) ||
        !(keep_quantile > 0.0 && keep_quantile <= 1.0)) {
        return -1;
    }
    if (crop_threshold(ticks, n, keep_quantile, &cap) != 0) {
        return -1;
    }
    for (size_t i = 0; i < n; i++) {
        if (classes[i] > 1) {
            return -1;
        }
        if (ticks[i] <= cap) {
            welford_add(&w[classes[i]], (double)ticks[i]);
        }
    }
    if (w[0].n < 2 || w[1].n < 2) {
        return -1;
    }
    out->mean0 = w[0].mean;
    out->mean1 = w[1].mean;
    out->kept0 = w[0].n;
    out->kept1 = w[1].n;
    out->t = welch_t(&w[0], &w[1]);
    return 0;
}
