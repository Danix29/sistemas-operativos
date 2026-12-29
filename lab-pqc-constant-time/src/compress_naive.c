/* INTENTIONALLY VULNERABLE (KyberSlash pattern). Do not reuse. */
#include "kernels.h"

uint16_t compress_naive(uint16_t x, unsigned d)
{
    uint32_t dividend = ((uint32_t)x << d) + MLKEM_Q / 2u;

    return (uint16_t)((dividend / MLKEM_Q) & ((1u << d) - 1u));
}
