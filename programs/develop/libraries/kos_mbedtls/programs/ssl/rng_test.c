/*
 * Minimal PSA RNG smoke test for KolibriOS Mbed TLS.
 */

#include "mbedtls/build_info.h"

#include "psa/crypto.h"

#include <stdio.h>
#include <stdint.h>

extern int mbedtls_load(void);
extern int mbedtls_psa_get_random(void *p_rng, unsigned char *output, size_t output_size);

static void print_hex(const unsigned char *buf, size_t len)
{
    for (size_t i = 0; i < len; ++i) {
        printf("%02x", buf[i]);
        if ((i + 1) % 16 == 0 || i + 1 == len) {
            printf("\n");
        } else {
            printf(" ");
        }
    }
}

int main(void)
{
    unsigned char random_bytes[32];

    if (mbedtls_load() != 0) {
        printf("mbedtls_load failed\n");
        return 1;
    }

    if (psa_crypto_init() != PSA_SUCCESS) {
        printf("psa_crypto_init failed\n");
        return 1;
    }

    if (mbedtls_psa_get_random(NULL, random_bytes, sizeof(random_bytes)) != 0) {
        printf("mbedtls_psa_get_random failed\n");
        return 1;
    }

    printf("mbedtls_psa_get_random ok\n");
    print_hex(random_bytes, sizeof(random_bytes));
    return 0;
}