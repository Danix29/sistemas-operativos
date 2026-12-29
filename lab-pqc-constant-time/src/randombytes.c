/* OS entropy source required by mlkem-native. */
#include <errno.h>
#include <stdio.h>
#include <sys/random.h>

#include "src/randombytes.h"

int randombytes(uint8_t *out, size_t outlen)
{
    size_t done = 0;

    while (done < outlen) {
        ssize_t n = getrandom(out + done, outlen - done, 0);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("getrandom");
            return -1;
        }
        done += (size_t)n;
    }
    return 0;
}
