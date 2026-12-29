# PQC constant-time lab: KyberSlash-style kernels, dudect-style harness, ML-KEM-768 bench.
# GNU make, Linux (CLOCK_MONOTONIC_RAW, getrandom, pthread barriers).

CC       ?= gcc
CFLAGS   := -std=c11 -Wall -Wextra -Werror -O2 -pthread
CPPFLAGS := -D_DEFAULT_SOURCE -Isrc -Iharness -Ithird_party/mlkem-native/mlkem \
            -DMLK_CONFIG_PARAMETER_SET=768 -DMLK_CONFIG_NAMESPACE_PREFIX=mlkem
LDLIBS   := -lm

# The naive kernel is optimised for size on purpose: at -O2 compilers turn
# "/ 3329" into multiply-and-shift and no division instruction is left to
# measure. GCC keeps the DIV at -Os; clang only at -Oz (check-div verifies it).
NAIVE_CFLAGS := $(if $(findstring clang,$(shell $(CC) --version)),-Oz,-Os)

BUILD := build

MLKEM_DIR  := third_party/mlkem-native/mlkem/src
MLKEM_SRCS := $(wildcard $(MLKEM_DIR)/*.c) $(wildcard $(MLKEM_DIR)/fips202/*.c)
MLKEM_OBJS := $(patsubst $(MLKEM_DIR)/%.c,$(BUILD)/mlkem/%.o,$(MLKEM_SRCS)) \
              $(BUILD)/src/randombytes.o

KERNEL_OBJS := $(BUILD)/src/compress_ct.o $(BUILD)/src/compress_naive.o \
               $(BUILD)/src/compress_softdiv.o $(BUILD)/src/memcmp_ct.o \
               $(BUILD)/src/memcmp_leaky.o

TESTS := $(BUILD)/test_compress $(BUILD)/test_memcmp $(BUILD)/test_stats $(BUILD)/test_mlkem
BINS  := $(BUILD)/dudect $(BUILD)/mlkem-bench

.PHONY: all test check-div demo bench clean
all: $(BINS) $(TESTS)

$(BUILD)/src/compress_naive.o: CFLAGS += $(NAIVE_CFLAGS)

$(BUILD)/mlkem/%.o: $(MLKEM_DIR)/%.c
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILD)/%.o: %.c
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILD)/test_compress: $(BUILD)/tests/test_compress.o $(KERNEL_OBJS)
$(BUILD)/test_memcmp: $(BUILD)/tests/test_memcmp.o $(KERNEL_OBJS)
$(BUILD)/test_stats: $(BUILD)/tests/test_stats.o $(BUILD)/harness/stats.o
$(BUILD)/test_mlkem: $(BUILD)/tests/test_mlkem.o $(MLKEM_OBJS)
$(BUILD)/dudect: $(BUILD)/harness/dudect.o $(BUILD)/harness/stats.o $(KERNEL_OBJS)
$(BUILD)/mlkem-bench: $(BUILD)/bench/mlkem_bench.o $(MLKEM_OBJS)

$(TESTS) $(BINS):
	$(CC) $(CFLAGS) $^ $(LDLIBS) -o $@

# Functional tests only: deterministic, safe to gate CI on.
test: $(TESTS) $(BINS) check-div
	@set -e; for t in $(TESTS); do ./$$t; done
	sh scripts/smoke.sh $(BUILD)/dudect $(BUILD)/mlkem-bench

check-div: $(BUILD)/src/compress_ct.o $(BUILD)/src/compress_naive.o
	sh scripts/check_div.sh $^

# Timing results depend on the machine; they are reported, never asserted.
demo: $(BUILD)/dudect
	./$(BUILD)/dudect

bench: $(BUILD)/mlkem-bench
	./$(BUILD)/mlkem-bench

clean:
	rm -rf $(BUILD)

-include $(shell find $(BUILD) -name '*.d' 2>/dev/null)
