/* dudect-style leakage test: fixed secret (class 0) against uniformly random
 * secrets (class 1), classes interleaved at random, Welch's t on the result.
 * |t| > 4.5 is evidence of a timing leak; |t| below it is only an absence of
 * evidence for this machine, compiler and sample count.
 *
 * Usage: dudect [--samples N] [target]
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "cli.h"
#include "kernels.h"
#include "stats.h"

#define LEAK_THRESHOLD 4.5
#define KEEP_QUANTILE 0.95
#define DEFAULT_SAMPLES 100000L
#define MIN_SAMPLES 100L
#define MAX_SAMPLES 10000000L
#define WARMUP 1000u

#define COEFFS 256u     /* one ML-KEM polynomial per sample */
#define COMPRESS_D 4u   /* du/dv width used by ML-KEM-768 ciphertexts (v) */
#define CT_BYTES 1088u  /* ML-KEM-768 ciphertext */

typedef union {
    uint16_t coeffs[COEFFS];
    uint8_t bytes[CT_BYTES];
} input_buf;

static volatile uint32_t sink;
static uint8_t reference_ct[CT_BYTES];

/* xorshift64* with a fixed seed: same class sequence and inputs on every run. */
static uint64_t rng_state = 0x9e3779b97f4a7c15ULL;

static uint64_t rng_next(void)
{
    rng_state ^= rng_state >> 12;
    rng_state ^= rng_state << 25;
    rng_state ^= rng_state >> 27;
    return rng_state * 0x2545f4914f6cdd1dULL;
}

static void fixed_coeffs(input_buf *in)
{
    memset(in->coeffs, 0, sizeof(in->coeffs));
}

static void random_coeffs(input_buf *in)
{
    for (size_t i = 0; i < COEFFS; i++) {
        in->coeffs[i] = (uint16_t)(rng_next() % MLKEM_Q);
    }
}

static void matching_ct(input_buf *in)
{
    memcpy(in->bytes, reference_ct, CT_BYTES);
}

static void random_ct(input_buf *in)
{
    for (size_t i = 0; i < CT_BYTES; i++) {
        in->bytes[i] = (uint8_t)rng_next();
    }
}

static void run_compress(uint16_t (*kernel)(uint16_t, unsigned), const input_buf *in)
{
    uint32_t acc = 0;

    for (size_t i = 0; i < COEFFS; i++) {
        acc ^= kernel(in->coeffs[i], COMPRESS_D);
    }
    sink ^= acc;
}

static void run_naive(const input_buf *in) { run_compress(compress_naive, in); }
static void run_softdiv(const input_buf *in) { run_compress(compress_softdiv, in); }
static void run_ct(const input_buf *in) { run_compress(compress_ct, in); }

static void run_leaky_cmp(const input_buf *in)
{
    sink ^= (uint32_t)leaky_memcmp(reference_ct, in->bytes, CT_BYTES);
}

static void run_ct_cmp(const input_buf *in)
{
    sink ^= (uint32_t)ct_memcmp(reference_ct, in->bytes, CT_BYTES);
}

typedef struct {
    const char *name;
    void (*fixed)(input_buf *);
    void (*random)(input_buf *);
    void (*run)(const input_buf *);
} target;

static const target targets[] = {
    {"compress_naive", fixed_coeffs, random_coeffs, run_naive},
    {"compress_softdiv", fixed_coeffs, random_coeffs, run_softdiv},
    {"compress_ct", fixed_coeffs, random_coeffs, run_ct},
    {"leaky_memcmp", matching_ct, random_ct, run_leaky_cmp},
    {"ct_memcmp", matching_ct, random_ct, run_ct_cmp},
};
#define TARGET_COUNT (sizeof(targets) / sizeof(targets[0]))

static int now_ns(uint64_t *out)
{
    struct timespec ts;

    if (clock_gettime(CLOCK_MONOTONIC_RAW, &ts) != 0) {
        perror("clock_gettime");
        return -1;
    }
    *out = (uint64_t)ts.tv_sec * 1000000000u + (uint64_t)ts.tv_nsec;
    return 0;
}

static int measure(const target *t, size_t samples, uint64_t *ticks, uint8_t *classes)
{
    /* Both candidates are built for every sample and then copied, so the two
     * classes do identical work before the timed region. */
    static input_buf fixed, random, input;

    for (size_t i = 0; i < samples + WARMUP; i++) {
        uint8_t cls = (uint8_t)(rng_next() >> 63);
        uint64_t start, stop;

        t->fixed(&fixed);
        t->random(&random);
        memcpy(&input, cls ? &random : &fixed, sizeof(input));

        if (now_ns(&start) != 0) {
            return -1;
        }
        t->run(&input);
        if (now_ns(&stop) != 0) {
            return -1;
        }
        if (i >= WARMUP) {
            ticks[i - WARMUP] = stop - start;
            classes[i - WARMUP] = cls;
        }
    }
    return 0;
}

static int report(const target *t, size_t samples, uint64_t *ticks, uint8_t *classes)
{
    timing_result r;
    double abs_t;

    if (measure(t, samples, ticks, classes) != 0) {
        return -1;
    }
    if (timing_analyze(ticks, classes, samples, KEEP_QUANTILE, &r) != 0) {
        fprintf(stderr, "error: cannot analyse %s (too few samples?)\n", t->name);
        return -1;
    }
    abs_t = r.t < 0.0 ? -r.t : r.t;
    printf("%-18s %12.1f %12.1f %12.2f  %s\n", t->name, r.mean0, r.mean1, abs_t,
           abs_t > LEAK_THRESHOLD ? "LEAK" : "no leak detected");
    return 0;
}

static int usage(const char *argv0)
{
    fprintf(stderr, "usage: %s [--samples %ld..%ld] [target]\ntargets:", argv0,
            MIN_SAMPLES, MAX_SAMPLES);
    for (size_t i = 0; i < TARGET_COUNT; i++) {
        fprintf(stderr, " %s", targets[i].name);
    }
    fputc('\n', stderr);
    return 2;
}

int main(int argc, char **argv)
{
    long samples = DEFAULT_SAMPLES;
    const target *only = NULL;
    uint64_t *ticks;
    uint8_t *classes;
    int status = EXIT_SUCCESS;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--samples") == 0) {
            samples = parse_count(i + 1 < argc ? argv[++i] : NULL, MIN_SAMPLES, MAX_SAMPLES);
            if (samples < 0) {
                return usage(argv[0]);
            }
            continue;
        }
        only = NULL;
        for (size_t k = 0; k < TARGET_COUNT; k++) {
            if (strcmp(argv[i], targets[k].name) == 0) {
                only = &targets[k];
            }
        }
        if (only == NULL) {
            return usage(argv[0]);
        }
    }

    ticks = malloc((size_t)samples * sizeof(*ticks));
    classes = malloc((size_t)samples);
    if (ticks == NULL || classes == NULL) {
        perror("malloc");
        free(ticks);
        free(classes);
        return EXIT_FAILURE;
    }
    for (size_t i = 0; i < CT_BYTES; i++) {
        reference_ct[i] = (uint8_t)rng_next();
    }

    printf("samples=%ld clock=CLOCK_MONOTONIC_RAW threshold=|t|>%.1f\n", samples,
           LEAK_THRESHOLD);
    printf("%-18s %12s %12s %12s  %s\n", "target", "fixed_ns", "random_ns", "|t|", "verdict");
    for (size_t k = 0; k < TARGET_COUNT; k++) {
        if ((only == NULL || only == &targets[k]) &&
            report(&targets[k], (size_t)samples, ticks, classes) != 0) {
            status = EXIT_FAILURE;
            break;
        }
    }
    free(ticks);
    free(classes);
    return status;
}
