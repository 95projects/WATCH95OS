/* SPDX-License-Identifier: MPL-2.0 */
/* Copyright (c) 2026 Quadrat */

/* GCC darf auch ohne C-Bibliothek Aufrufe von memcpy/memset erzeugen. */
#include <stddef.h>

void *memcpy(void *ziel, const void *quelle, size_t n)
{
    unsigned char *z = ziel;
    const unsigned char *q = quelle;
    while (n--)
        *z++ = *q++;
    return ziel;
}

void *memset(void *ziel, int wert, size_t n)
{
    unsigned char *z = ziel;
    while (n--)
        *z++ = (unsigned char)wert;
    return ziel;
}
