#include <mbedtls/entropy.h>
#include <mbedtls/entropy_poll.h>

#include <stdio.h>

/* mbedTLS's entropy on Android: /dev/urandom, which bionic seeds from the
 * kernel's random source. */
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
