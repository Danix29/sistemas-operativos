#include <math.h>
#include <stdint.h>

#include "check.h"
#include "stats.h"

static void test_known_value(void)
{
    const uint64_t ticks[] = {1, 4, 2, 5, 3, 6};
    const uint8_t cls[] = {0, 1, 0, 1, 0, 1};
    timing_result r;

    CHECK(timing_analyze(ticks, cls, 6, 1.0, &r) == 0);
    CHECK(r.kept0 == 3 && r.kept1 == 3);
    CHECK(fabs(r.mean0 - 2.0) < 1e-9 && fabs(r.mean1 - 5.0) < 1e-9);
    CHECK(fabs(r.t - (-3.0 / sqrt(2.0 / 3.0))) < 1e-9);
}

static void test_identical_classes_give_zero(void)
{
    const uint64_t ticks[] = {10, 10, 12, 12, 14, 14};
    const uint8_t cls[] = {0, 1, 0, 1, 0, 1};
    timing_result r;

    CHECK(timing_analyze(ticks, cls, 6, 1.0, &r) == 0);
    CHECK(fabs(r.t) < 1e-9);
}

static void test_outlier_is_cropped(void)
{
    uint64_t ticks[100];
    uint8_t cls[100];
    timing_result r;

    for (int i = 0; i < 100; i++) {
        cls[i] = (uint8_t)(i & 1);
        ticks[i] = 100u + (uint64_t)((i / 2) % 3);
    }
    ticks[0] = 1000000u;
    CHECK(timing_analyze(ticks, cls, 100, 0.95, &r) == 0);
    CHECK(r.kept0 == 49 && r.kept1 == 50);
    CHECK(r.mean0 < 103.0);
}

static void test_noiseless_difference_is_a_leak(void)
{
    const uint64_t ticks[] = {10, 20, 10, 20};
    const uint8_t cls[] = {0, 1, 0, 1};
    timing_result r;

    CHECK(timing_analyze(ticks, cls, 4, 1.0, &r) == 0);
    CHECK(isinf(r.t) && r.t < 0.0);
}

static void test_invalid_input_is_rejected(void)
{
    const uint64_t ticks[] = {1, 2, 3, 4};
    const uint8_t one_class[] = {0, 0, 0, 0};
    const uint8_t bad_class[] = {0, 1, 2, 1};
    const uint8_t cls[] = {0, 1, 0, 1};
    timing_result r;

    CHECK(timing_analyze(NULL, cls, 4, 1.0, &r) == -1);
    CHECK(timing_analyze(ticks, NULL, 4, 1.0, &r) == -1);
    CHECK(timing_analyze(ticks, cls, 4, 1.0, NULL) == -1);
    CHECK(timing_analyze(ticks, cls, 0, 1.0, &r) == -1);
    CHECK(timing_analyze(ticks, cls, 4, 0.0, &r) == -1);
    CHECK(timing_analyze(ticks, cls, 4, 1.5, &r) == -1);
    CHECK(timing_analyze(ticks, one_class, 4, 1.0, &r) == -1);
    CHECK(timing_analyze(ticks, bad_class, 4, 1.0, &r) == -1);
}

int main(void)
{
    test_known_value();
    test_identical_classes_give_zero();
    test_outlier_is_cropped();
    test_noiseless_difference_is_a_leak();
    test_invalid_input_is_rejected();
    puts("ok test_stats");
    return 0;
}
