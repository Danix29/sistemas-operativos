/* INTENTIONALLY VULNERABLE. EMULATION, not what x86-64 executes for "/":
 * restoring long division as a core without a hardware divider would run it,
 * skipping the leading zeros of the dividend, so its duration follows the
 * magnitude of the secret. It exists to give the harness a division leak that
 * does not depend on the host CPU.
 */
#include "kernels.h"

static uint32_t long_division(uint32_t dividend, uint32_t divisor)
{
    uint32_t quotient = 0;
    uint32_t remainder = 0;
    unsigned bits = 0;

    for (uint32_t v = dividend; v != 0; v >>= 1) {
        bits++;
    }
    while (bits-- > 0) {
        remainder = (remainder << 1) | ((dividend >> bits) & 1u);
        if (remainder >= divisor) {
            remainder -= divisor;
            quotient |= 1u << bits;
        }
    }
    return quotient;
}

uint16_t compress_softdiv(uint16_t x, unsigned d)
{
    uint32_t dividend = ((uint32_t)x << d) + MLKEM_Q / 2u;

    return (uint16_t)(long_division(dividend, MLKEM_Q) & ((1u << d) - 1u));
}
