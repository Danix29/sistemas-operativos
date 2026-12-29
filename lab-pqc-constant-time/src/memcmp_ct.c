#include "kernels.h"

/* Hides a value from the optimiser so it cannot reintroduce an early exit. */
static inline uint32_t value_barrier(uint32_t v)
{
    __asm__ __volatile__("" : "+r"(v));
    return v;
}

int ct_memcmp(const void *a, const void *b, size_t len)
{
    const uint8_t *pa = a;
    const uint8_t *pb = b;
    uint32_t diff = 0;

    for (size_t i = 0; i < len; i++) {
        diff = value_barrier(diff | (uint32_t)(pa[i] ^ pb[i]));
    }
    /* diff is in [0, 255]: the top bit of (0 - diff) is set iff diff != 0. */
    return (int)((0u - diff) >> 31);
}
