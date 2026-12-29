#include <stdint.h>
#include <string.h>

#include "check.h"
#include "kernels.h"

#define LEN 1088 /* ML-KEM-768 ciphertext */

typedef int (*cmp_fn)(const void *, const void *, size_t);

static void exercise(cmp_fn cmp)
{
    static uint8_t a[LEN], b[LEN];

    memset(a, 0x5a, LEN);
    memcpy(b, a, LEN);
    CHECK(cmp(a, b, LEN) == 0);
    CHECK(cmp(a, b, 0) == 0);

    /* Every position and every single-bit difference must be caught. */
    for (size_t i = 0; i < LEN; i++) {
        for (unsigned bit = 0; bit < 8; bit++) {
            b[i] ^= (uint8_t)(1u << bit);
            CHECK(cmp(a, b, LEN) == 1);
            b[i] = a[i];
        }
    }
}

int main(void)
{
    exercise(ct_memcmp);
    exercise(leaky_memcmp);
    puts("ok test_memcmp");
    return 0;
}
