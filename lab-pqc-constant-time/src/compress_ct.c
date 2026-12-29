#include "kernels.h"

/* ceil(2^36 / 3329). The quotient is exact for every dividend this kernel can
 * build (x < q, d <= 11); tests/test_compress.c checks it exhaustively. */
#define BARRETT_M 20642679ULL
#define BARRETT_SHIFT 36u

uint16_t compress_ct(uint16_t x, unsigned d)
{
    uint64_t dividend = ((uint64_t)x << d) + MLKEM_Q / 2u;
    uint64_t quotient = (dividend * BARRETT_M) >> BARRETT_SHIFT;

    return (uint16_t)(quotient & ((1u << d) - 1u));
}
