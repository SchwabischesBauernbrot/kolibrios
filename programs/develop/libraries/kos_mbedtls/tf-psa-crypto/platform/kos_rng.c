/*
 * KolibriOS external RNG for Mbed TLS PSA Crypto.
 */

#include "psa/crypto.h"

#include <stddef.h>
#include <stdint.h>

#if defined(MBEDTLS_PSA_CRYPTO_EXTERNAL_RNG)

#if !defined(__i386__) && !defined(__x86_64__)
#error "Kolibri external RNG currently requires x86 rdseed/rdrand support"
#endif

static int hw_rng_initialized = 0;
static int has_rdrand = 0;
static int has_rdseed = 0;

static void kolibri_init_hw_rng_features(void)
{
    uint32_t eax, ebx, ecx, edx;

    /* Check for RDRAND (CPUID.01H:ECX.RDRAND[bit 30]) */
    eax = 1;
    __asm__ volatile("cpuid"
                     : "+a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx)
                     :
                     : "cc");
    has_rdrand = (ecx & (1u << 30)) != 0;

    /* Check for RDSEED (CPUID.(EAX=07H, ECX=0H):EBX.RDSEED[bit 18]) */
    eax = 7;
    ecx = 0;
    __asm__ volatile("cpuid"
                     : "+a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx)
                     :
                     : "cc");
    has_rdseed = (ebx & (1u << 18)) != 0;

    hw_rng_initialized = 1;
}

static int kolibri_rdrand32(uint32_t *value)
{
    unsigned char ok;

    __asm__ volatile("rdrand %0; setc %1"
                     : "=r"(*value), "=qm"(ok)
                     :
                     : "cc");

    return ok != 0;
}

static int kolibri_rdseed32(uint32_t *value)
{
    unsigned char ok;

    __asm__ volatile("rdseed %0; setc %1"
                     : "=r"(*value), "=qm"(ok)
                     :
                     : "cc");

    return ok != 0;
}

static int kolibri_fill_random_bytes(uint8_t *output, size_t len)
{
    size_t offset = 0;

    if (!hw_rng_initialized) {
        kolibri_init_hw_rng_features();
    }

    if (!has_rdseed && !has_rdrand) {
        return -1;
    }

    while (offset < len) {
        uint32_t value = 0;
        int retries;
        int got_value = 0;

        if (has_rdseed) {
            retries = 32;
            while (retries-- > 0) {
                if (kolibri_rdseed32(&value)) {
                    got_value = 1;
                    break;
                }
            }
        }

        if (!got_value && has_rdrand) {
            retries = 32;
            while (retries-- > 0) {
                if (kolibri_rdrand32(&value)) {
                    got_value = 1;
                    break;
                }
            }
        }

        if (!got_value) {
            return -1;
        }

        for (size_t byte_index = 0; byte_index < sizeof(value) && offset < len; ++byte_index) {
            output[offset++] = (uint8_t) (value >> (8 * byte_index));
        }
    }

    return 0;
}

psa_status_t mbedtls_psa_external_get_random(
    mbedtls_psa_external_random_context_t *context,
    uint8_t *output,
    size_t output_size,
    size_t *output_length)
{
    (void) context;

    if (output == NULL || output_length == NULL) {
        return PSA_ERROR_INVALID_ARGUMENT;
    }

    if (kolibri_fill_random_bytes(output, output_size) != 0) {
        return PSA_ERROR_INSUFFICIENT_ENTROPY;
    }

    *output_length = output_size;
    return PSA_SUCCESS;
}

#endif /* MBEDTLS_PSA_CRYPTO_EXTERNAL_RNG */