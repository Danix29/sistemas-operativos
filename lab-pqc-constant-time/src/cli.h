#ifndef LAB_CLI_H
#define LAB_CLI_H

#include <errno.h>
#include <stdlib.h>

/* Parses a decimal integer in [min, max]; returns -1 on anything else. */
static inline long parse_count(const char *s, long min, long max)
{
    char *end = NULL;
    long v;

    if (s == NULL || *s < '0' || *s > '9') {
        return -1;
    }
    errno = 0;
    v = strtol(s, &end, 10);
    if (errno != 0 || *end != '\0' || v < min || v > max) {
        return -1;
    }
    return v;
}

#endif
