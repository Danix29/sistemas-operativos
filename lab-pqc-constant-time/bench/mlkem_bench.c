/* Throughput of ML-KEM-768 keygen/encaps/decaps on 1, 2 and 4 POSIX threads.
 * A barrier releases all workers together; each one records its own start and
 * end under a mutex, and the wall time is (latest end - earliest start).
 *
 * Usage: bench [--iterations N]   (operations per thread)
 */
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "cli.h"
#include "mlkem_native.h"

#define DEFAULT_ITERATIONS 5000L
#define MAX_ITERATIONS 1000000L
#define MAX_THREADS 4

typedef enum { OP_KEYGEN, OP_ENCAPS, OP_DECAPS, OP_COUNT } operation;

static const char *const op_names[OP_COUNT] = {"keygen", "encaps", "decaps"};

typedef struct {
    pthread_barrier_t barrier;
    pthread_mutex_t lock; /* guards first_start, last_end and failed */
    operation op;
    long iterations;
    double first_start, last_end;
    int failed;
} run_state;

static double now_s(void)
{
    struct timespec ts;

    if (clock_gettime(CLOCK_MONOTONIC_RAW, &ts) != 0) {
        perror("clock_gettime");
        exit(EXIT_FAILURE);
    }
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

/* Errors in setup of the threading primitives leave nothing to recover. */
static void must(int err, const char *what)
{
    if (err != 0) {
        fprintf(stderr, "error: %s: %s\n", what, strerror(err));
        exit(EXIT_FAILURE);
    }
}

static void *worker(void *arg)
{
    run_state *s = arg;
    uint8_t pk[MLKEM768_PUBLICKEYBYTES], sk[MLKEM768_SECRETKEYBYTES];
    uint8_t ct[MLKEM768_CIPHERTEXTBYTES];
    uint8_t ss_enc[MLKEM768_BYTES], ss_dec[MLKEM768_BYTES];
    double start, end;
    int failed = 0;
    int rc;

    /* Key material is private to the thread and prepared before the barrier. */
    failed |= mlkem_keypair(pk, sk) != 0;
    failed |= mlkem_enc(ct, ss_enc, pk) != 0;

    rc = pthread_barrier_wait(&s->barrier);
    if (rc != 0 && rc != PTHREAD_BARRIER_SERIAL_THREAD) {
        must(rc, "pthread_barrier_wait");
    }

    start = now_s();
    for (long i = 0; i < s->iterations && !failed; i++) {
        switch (s->op) {
        case OP_KEYGEN:
            failed |= mlkem_keypair(pk, sk) != 0;
            break;
        case OP_ENCAPS:
            failed |= mlkem_enc(ct, ss_enc, pk) != 0;
            break;
        case OP_DECAPS:
            failed |= mlkem_dec(ss_dec, ct, sk) != 0;
            break;
        case OP_COUNT:
            failed = 1;
            break;
        }
    }
    end = now_s();

    if (s->op == OP_DECAPS && memcmp(ss_enc, ss_dec, sizeof(ss_enc)) != 0) {
        failed = 1;
    }

    must(pthread_mutex_lock(&s->lock), "pthread_mutex_lock");
    if (start < s->first_start) {
        s->first_start = start;
    }
    if (end > s->last_end) {
        s->last_end = end;
    }
    s->failed |= failed;
    must(pthread_mutex_unlock(&s->lock), "pthread_mutex_unlock");
    return NULL;
}

/* Returns operations per second, or a negative value if any operation failed. */
static double run(operation op, unsigned threads, long iterations)
{
    pthread_t ids[MAX_THREADS];
    run_state s = {.op = op, .iterations = iterations, .first_start = 1e300};

    must(pthread_barrier_init(&s.barrier, NULL, threads), "pthread_barrier_init");
    must(pthread_mutex_init(&s.lock, NULL), "pthread_mutex_init");
    for (unsigned i = 0; i < threads; i++) {
        must(pthread_create(&ids[i], NULL, worker, &s), "pthread_create");
    }
    for (unsigned i = 0; i < threads; i++) {
        must(pthread_join(ids[i], NULL), "pthread_join");
    }
    must(pthread_mutex_destroy(&s.lock), "pthread_mutex_destroy");
    must(pthread_barrier_destroy(&s.barrier), "pthread_barrier_destroy");

    if (s.failed) {
        return -1.0;
    }
    return (double)threads * (double)iterations / (s.last_end - s.first_start);
}

int main(int argc, char **argv)
{
    static const unsigned thread_counts[] = {1, 2, 4};
    long iterations = DEFAULT_ITERATIONS;

    if (argc != 1) {
        if (argc != 3 || strcmp(argv[1], "--iterations") != 0 ||
            (iterations = parse_count(argv[2], 1, MAX_ITERATIONS)) < 0) {
            fprintf(stderr, "usage: %s [--iterations 1..%ld]\n", argv[0], MAX_ITERATIONS);
            return 2;
        }
    }

    printf("ML-KEM-768, %ld operations per thread\n", iterations);
    printf("%-8s %7s %12s %9s\n", "op", "threads", "ops/s", "speedup");
    for (operation op = OP_KEYGEN; op < OP_COUNT; op++) {
        double single = 0.0;

        for (size_t k = 0; k < sizeof(thread_counts) / sizeof(thread_counts[0]); k++) {
            double rate = run(op, thread_counts[k], iterations);

            if (rate < 0.0) {
                fprintf(stderr, "error: %s failed\n", op_names[op]);
                return EXIT_FAILURE;
            }
            if (k == 0) {
                single = rate;
            }
            printf("%-8s %7u %12.0f %8.2fx\n", op_names[op], thread_counts[k], rate,
                   rate / single);
        }
    }
    return EXIT_SUCCESS;
}
