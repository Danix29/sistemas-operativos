/* INTENTIONALLY VULNERABLE: positive control for the timing harness. */
#include "kernels.h"

int leaky_memcmp(const void *a, const void *b, size_t len)
{
    const uint8_t *pa = a;
    const uint8_t *pb = b;

    for (size_t i = 0; i < len; i++) {
        if (pa[i] != pb[i]) {
            return 1;
        }
    }
    return 0;
}
