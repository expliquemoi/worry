#include <mbedtls/entropy.h>
#include <mbedtls/entropy_poll.h>

#include <string.h>

#ifdef _WIN32
#include <windows.h>
#include <bcrypt.h>
int mbedtls_hardware_poll(void *data, unsigned char *output, size_t len, size_t *olen)
{
    (void)data;
    *olen = 0;
    if (BCryptGenRandom(NULL, output, (ULONG)len, BCRYPT_USE_SYSTEM_PREFERRED_RNG) != 0)
        return MBEDTLS_ERR_ENTROPY_SOURCE_FAILED;
    *olen = len;
    return 0;
}
#else
#include <stdio.h>
int mbedtls_hardware_poll(void *data, unsigned char *output, size_t len, size_t *olen)
{
    (void)data;
    *olen = 0;
    FILE *file = fopen("/dev/urandom", "rb");
    if (!file) return MBEDTLS_ERR_ENTROPY_SOURCE_FAILED;
    const size_t got = fread(output, 1, len, file);
    fclose(file);
    if (got != len) return MBEDTLS_ERR_ENTROPY_SOURCE_FAILED;
    *olen = len;
    return 0;
}
#endif
