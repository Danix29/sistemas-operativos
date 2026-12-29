# lab-pqc-constant-time

Experimental extension, **not part of the course practices**: what an operating
system and a compiler do to "constant-time" code, using ML-KEM (FIPS 203) as the
example. Companion to
[pqc-notes, Note 04: Side channels in ML-KEM and ML-DSA](https://github.com/Danix29/pqc-notes/blob/main/notes/04-side-channels-mlkem-mldsa.md).
A deeper audit (ISA matrix, Valgrind/TIMECOP, Rust ML-KEM) lives in
[mlkem-ct-lab](https://github.com/Danix29/mlkem-ct-lab).

Educational code. The `naive`, `softdiv` and `leaky` functions are intentionally
vulnerable; do not reuse them.

## Build and run

Linux x86-64 with GNU make and GCC or clang (WSL2 works).

```bash
make          # -std=c11 -Wall -Wextra -Werror -O2
make test     # functional tests, static DIV check, CLI smoke test
make demo     # timing harness (optionally: ./build/dudect --samples N target)
make bench    # ML-KEM-768 on 1, 2 and 4 threads
```

## What is compared

| Target | What it does |
|---|---|
| `compress_naive` | `Compress_d` with `/ 3329` on a secret dividend (KyberSlash pattern). Built with `-Os` (GCC) or `-Oz` (clang) so the hardware `DIV` survives. |
| `compress_softdiv` | **Emulation** of a core without a hardware divider: software long division whose iteration count depends on the dividend. It is not what x86-64 runs for `/`. |
| `compress_ct` | Multiply-and-shift with `M = ceil(2^36 / 3329)`; checked exhaustively for all `x < 3329`, `d` in {1, 4, 5, 10, 11}. |
| `leaky_memcmp` | Early-exit comparison, the positive control. |
| `ct_memcmp` | Accumulates differences; no early exit. |

`make check-div` disassembles the objects: `compress_ct` must contain 0
divisions and `compress_naive` at least 1.

## Timing method

`dudect`-style: two classes (fixed secret, random secret) interleaved at random,
`clock_gettime(CLOCK_MONOTONIC_RAW)` around a batch (256 coefficients, or one
1088-byte comparison), samples above the pooled 95th percentile discarded,
Welch's t-test, 1,000 warm-up samples dropped. `|t| > 4.5` is reported as a
leak. A value below it means no evidence on this setup, not proof of constant
time.

## Results

Measured on 2026-12-29: Intel Core i7-14700HX laptop, WSL2 (kernel 6.18.58.1),
Ubuntu 26.04, GCC 15.2.0. **30 independent runs** of 100,000 samples each:

| Target | Runs with `\|t\| > 4.5` | Median `\|t\|` | Range of `\|t\|` | Median ns, fixed / random |
|---|--:|--:|--:|--:|
| `compress_softdiv` (emulated) | **30 / 30** | 1055.50 | 856.05 to 4295.91 | 2724.3 / 7232.8 |
| `leaky_memcmp` | **30 / 30** | 1425.26 | 814.36 to 6787.31 | 399.9 / 30.1 |
| `compress_naive` (real `DIV`) | 5 / 30 | 2.22 | 0.02 to 30.67 | 540.3 / 542.3 |
| `compress_ct` | 0 / 30 | 0.52 | 0.08 to 1.57 | 358.6 / 358.4 |
| `ct_memcmp` | 0 / 30 | 0.54 | 0.01 to 1.72 | 530.4 / 531.2 |

### Reading the `compress_naive` row

The division instruction is in the binary, yet this host does not show the leak
reliably: most runs look identical to constant time and a few cross the
threshold. The cause of those few was not determined (a virtualised, hybrid-core
CPU offers no way here to control which physical core runs the test). Treat it as
**inconclusive**, not as safe: `DIV` latency is data-dependent on many cores, and
[KyberSlash](https://kyberslash.cr.yp.to/) recovered keys on ARM Cortex-A7 and
Cortex-M4. This is why the lab also inspects the binary.

The compiler matters as much as the source: GCC 15 keeps the `DIV` at `-Os`,
clang 21 removes it at `-Os` and keeps it at `-Oz`.

## ML-KEM-768 thread scaling

[mlkem-native](https://github.com/pq-code-package/mlkem-native) v2.1.0, portable
C only (see [`VENDORED.md`](third_party/mlkem-native/VENDORED.md)). PQClean, the
usual source of clean C implementations, was archived in 2026.

Each thread owns its keys; a `pthread_barrier_t` releases them together and a
mutex collects the earliest start and latest end. Median of **9 runs**, 20,000
operations per thread, same machine:

| Operation | 1 thread (ops/s) | 2 threads | 4 threads | Speed-up 2 / 4 |
|---|--:|--:|--:|--:|
| keygen | 20,472 | 39,037 | 73,761 | 1.91x / 3.64x |
| encaps | 20,642 | 38,954 | 67,610 | 1.93x / 3.52x |
| decaps | 15,883 | 28,140 | 50,462 | 1.86x / 3.73x |

Variance between runs was large (single-thread decaps ranged from 8,324 to
17,698 ops/s): threads are not pinned, the CPU mixes performance and efficiency
cores and WSL2 adds its own scheduling. Read the figures as the shape of the
scaling, not as a library benchmark.

## Layout

```text
src/          compression and comparison kernels, randombytes (getrandom)
harness/      Welch's t-test (stats.c) and the measurement loop (dudect.c)
bench/        POSIX threads benchmark
tests/        functional tests
scripts/      static DIV check and CLI smoke test
third_party/  vendored mlkem-native
```

## Limitations

No Valgrind taint analysis, no cycle counter, no CPU isolation or frequency
pinning, and x86-64 only for the static check. CI compiles, runs the functional
tests with GCC and clang and prints the harness output, but never fails on a
timing value: shared runners are too noisy for that.
