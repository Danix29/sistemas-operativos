# Operating Systems — UAH (`sistemas-operativos`)

**POSIX systems programming in C & constant-time PQC labs** (*Sistemas Operativos · Universidad de Alcalá, GII · 2025–26*) — from a custom **fork/pipe/execvp minishell** and **mutex-synchronized pthreads race simulator** to a **C11 constant-time side-channel & multithreaded ML-KEM-768 lab** (`lab-pqc-constant-time/`).

[![CI](https://github.com/Danix29/sistemas-operativos/actions/workflows/ci.yml/badge.svg)](https://github.com/Danix29/sistemas-operativos/actions/workflows/ci.yml)
![C11](https://img.shields.io/badge/C-C11_POSIX-00599C?style=flat-square&logo=c&logoColor=white)
![pthreads](https://img.shields.io/badge/Concurrency-pthreads_%2B_mutex-F97316?style=flat-square)
![PQC](https://img.shields.io/badge/ML--KEM--768-mlkem--native_v2.1.0-0891B2?style=flat-square)
![UAH](https://img.shields.io/badge/UAH-GII_2025--26-085041?style=flat-square)
[![License: MIT](https://img.shields.io/badge/License-MIT-334155?style=flat-square)](LICENSE)

---

## Native Linux execution (`minishell` & `simula_car`)

Compiled with `GCC 13.3.0` on Ubuntu 24.04 x86_64 and captured directly from real stdout:

![Real terminal execution of minishell and simula_car](docs/assets/so-terminal-showcase.png)

---

## Experimental PQC extension — [`lab-pqc-constant-time/`](lab-pqc-constant-time/)

Benchmarked and tested directly on Linux x86_64 (`GCC 13.3.0`, `CLOCK_MONOTONIC_RAW`, `mlkem-native v2.1.0` vendored under MIT):

![ML-KEM-768 multi-threaded throughput and dudect Welch t-test results](docs/assets/pqc-ct-benchmarks.png)

### `mlkem-bench` — ML-KEM-768 scaling (5,000 ops/thread, pthread barrier)

| Operation | 1 thread (ops/s) | 2 threads (ops/s) | 4 threads (ops/s) | 4T speedup |
|---|--:|--:|--:|--:|
| **KeyGen** | 11,456 | 20,039 (`1.75×`) | **44,110** | **3.85×** |
| **Encapsulate** | 12,116 | 21,418 (`1.77×`) | **45,536** | **3.76×** |
| **Decapsulate** | 9,727 | 18,312 (`1.88×`) | **33,540** | **3.45×** |

### `dudect` timing leak check (200,000 samples, threshold `|t| > 4.5`)

| Kernel | Fixed mean (ns) | Random mean (ns) | Welch `\|t\|` | Verdict |
|---|--:|--:|--:|---|
| `leaky_memcmp` | 840.8 | 33.5 | **17,131.07** | **LEAK** (early exit) |
| `compress_softdiv` | 4,005.5 | 8,406.7 | **1,338.45** | **LEAK** (KyberSlash-style) |
| `compress_ct` | 603.3 | 603.5 | **1.49** | **No leak** (Barrett mul-shift) |
| `compress_naive` | 1,358.7 | 1,358.8 | **0.64** | No leak on fixed-latency HW divider |
| `ct_memcmp` | 838.5 | 838.6 | **0.49** | **No leak** (branchless XOR-OR) |

- **Static disassembly audit (`scripts/check_div.sh`):** `compress_ct=0` division instructions vs `compress_naive=1`.
- **Functional tests:** `ok check_div`, `ok test_compress (all x < q, d ∈ {1,4,5,10,11})`, `ok test_memcmp`, `ok test_stats`, `ok test_mlkem`, `ok smoke`.
- **Related work:** [`mlkem-ct-lab`](https://github.com/Danix29/mlkem-ct-lab) · [`pqc-notes` Note 04](https://github.com/Danix29/pqc-notes/blob/main/notes/04-side-channels-mlkem-mldsa.md) · [`pqc-notes` Note 07](https://github.com/Danix29/pqc-notes/blob/main/notes/07-constant-time-mlkem.md).

---

## Coursework architecture

```mermaid
flowchart LR
    subgraph P2["Práctica 2 · minishell"]
        IN["entrada_minishell<br/>parser"] --> INT["internas (cd / exit)"]
        IN --> RED["redirecciones<br/>&lt; · &gt; · &gt;&gt; (dup2)"]
        RED --> PIP["ejecutar<br/>fork · pipe · execvp · waitpid"]
        PIP --> MEM["libmemoria<br/>cleanup"]
    end
    subgraph P3["Práctica 3 · simula_car"]
        MAIN["main()<br/>pthread_create × 8"] --> CAR["funcion_coche()<br/>rand_r() re-entrant"]
        CAR --> M1["mutex_output<br/>serialized printf"]
        CAR --> M2["mutex_clasificacion<br/>race-free podium"]
        M2 --> JOIN["pthread_join × 8<br/>final ranking"]
    end
```

### Core POSIX modules

| Practice | Directory | Highlights | Key APIs |
|---|---|---|---|
| **Práctica 2** | [`practica2-minishell/`](practica2-minishell/) | Custom Unix shell with built-ins (`cd`, `exit`), `<` / `>` / `>>` redirections, arbitrary-length `\|` pipelines, `libshell.a` static archive, clean signal restoration and heap cleanup | `fork`, `execvp`, `waitpid`, `pipe`, `dup2`, `open`, `sigaction` |
| **Práctica 3** | [`practica3-hilos/`](practica3-hilos/) | 8-car concurrent race simulation preventing stdout interleaving and shared-array data races via dual POSIX mutexes and re-entrant `rand_r()` seeded with `id + time(NULL) + pthread_self()` | `pthread_create`, `pthread_join`, `pthread_mutex_lock/unlock`, `rand_r`, `sleep` |
| **Extension** | [`lab-pqc-constant-time/`](lab-pqc-constant-time/) | C11 KyberSlash-style constant-time kernels, `dudect` Welch $t$-test harness, `objdump` division audit, and multithreaded `mlkem-native v2.1.0` benchmark (GCC + Clang CI) | `pthread_barrier_t`, `clock_gettime(CLOCK_MONOTONIC_RAW)`, `getrandom` |

---

## Build & test

```bash
# Práctica 2 — minishell
make -C practica2-minishell
./practica2-minishell/minishell

# Práctica 3 — simula_car
make -C practica3-hilos
./practica3-hilos/simula_car

# Experimental PQC constant-time lab (GCC or Clang)
make -C lab-pqc-constant-time all test
./lab-pqc-constant-time/build/dudect --samples 200000
./lab-pqc-constant-time/build/mlkem-bench
```

---

## Repository structure

```text
sistemas-operativos/
├── .github/workflows/ci.yml        # GCC + Clang CI builds & deterministic tests
├── docs/assets/                    # Linux terminal captures & benchmark charts
├── practica2-minishell/            # Custom POSIX shell + Makefile (libshell.a)
├── practica3-hilos/                # Concurrent race simulator (pthreads + mutex)
└── lab-pqc-constant-time/          # C11 constant-time lab + mlkem-native v2.1.0
```

---

<sub>Sistemas Operativos · Grado en Ingeniería Informática · Universidad de Alcalá (2025–26) · [MIT License](LICENSE)</sub>
