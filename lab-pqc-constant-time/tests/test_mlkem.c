#include <stdint.h>
#include <string.h>

#include "check.h"
#include "mlkem_native.h"

#define ROUNDS 20

static void test_roundtrip_and_implicit_rejection(void)
{
    uint8_t pk[MLKEM768_PUBLICKEYBYTES], sk[MLKEM768_SECRETKEYBYTES];
    uint8_t ct[MLKEM768_CIPHERTEXTBYTES];
    uint8_t ss_enc[MLKEM768_BYTES], ss_dec[MLKEM768_BYTES];

    CHECK(mlkem_keypair(pk, sk) == 0);
    CHECK(mlkem_enc(ct, ss_enc, pk) == 0);
    CHECK(mlkem_dec(ss_dec, ct, sk) == 0);
    CHECK(memcmp(ss_enc, ss_dec, sizeof(ss_enc)) == 0);

    /* FIPS 203 implicit rejection: no error, but an unrelated key. */
    ct[0] ^= 0x01;
    CHECK(mlkem_dec(ss_dec, ct, sk) == 0);
    CHECK(memcmp(ss_enc, ss_dec, sizeof(ss_enc)) != 0);
}

static void test_keypairs_differ(void)
{
    uint8_t pk_a[MLKEM768_PUBLICKEYBYTES], sk_a[MLKEM768_SECRETKEYBYTES];
    uint8_t pk_b[MLKEM768_PUBLICKEYBYTES], sk_b[MLKEM768_SECRETKEYBYTES];

    CHECK(mlkem_keypair(pk_a, sk_a) == 0);
    CHECK(mlkem_keypair(pk_b, sk_b) == 0);
    CHECK(memcmp(pk_a, pk_b, sizeof(pk_a)) != 0);
}

int main(void)
{
    for (int i = 0; i < ROUNDS; i++) {
        test_roundtrip_and_implicit_rejection();
    }
    test_keypairs_differ();
    puts("ok test_mlkem");
    return 0;
}
