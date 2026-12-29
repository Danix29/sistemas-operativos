/* ML-KEM coefficient compression (FIPS 203 Compress_d) and buffer comparison,
 * each in a constant-time and a deliberately leaky flavour.
 */
#ifndef LAB_KERNELS_H
#define LAB_KERNELS_H

#include <stddef.h>
#include <stdint.h>

#define MLKEM_Q 3329u

/* All compress_* kernels require x < MLKEM_Q (secret) and 1 <= d <= 11 (public). */

/* Constant time: multiply-and-shift, no division, no secret-dependent branch. */
uint16_t compress_ct(uint16_t x, unsigned d);

/* KyberSlash pattern: the dividend is secret. Built with -Os to keep the DIV. */
uint16_t compress_naive(uint16_t x, unsigned d);

/* EMULATION of a core without a hardware divider: software long division whose
 * iteration count depends on the dividend. Leaks by construction. */
uint16_t compress_softdiv(uint16_t x, unsigned d);

/* Both return 0 when the buffers are equal and 1 otherwise. */
int ct_memcmp(const void *a, const void *b, size_t len);
int leaky_memcmp(const void *a, const void *b, size_t len); /* early exit */

#endif
