#include <stdint.h>

#include "check.h"
#include "kernels.h"

/* Independent oracle: the multiple of q nearest to x * 2^d, found by search,
 * so it shares no arithmetic trick with the kernels under test. */
static uint16_t oracle(uint32_t x, unsigned d)
{
    uint64_t target = (uint64_t)x << d;
    uint64_t y = 0;

    while ((y + 1) * MLKEM_Q <= target + MLKEM_Q / 2u) {
        y++;
    }
    return (uint16_t)(y & ((1u << d) - 1u));
}

int main(void)
{
    static const unsigned widths[] = {1, 4, 5, 10, 11}; /* used by ML-KEM */

    for (size_t w = 0; w < sizeof(widths) / sizeof(widths[0]); w++) {
        unsigned d = widths[w];
        for (uint16_t x = 0; x < MLKEM_Q; x++) {
            uint16_t expected = oracle(x, d);
            CHECK(compress_ct(x, d) == expected);
            CHECK(compress_naive(x, d) == expected);
            CHECK(compress_softdiv(x, d) == expected);
        }
    }
    puts("ok test_compress (all x < q, d in {1,4,5,10,11})");
    return 0;
}
