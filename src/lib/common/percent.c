// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: LGPL-3.0-or-later

#include <errno.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "common/percent.h"

static bool hex_value(char c, unsigned *ret) {
    if (c >= '0' && c <= '9') {
        *ret = (unsigned) (c - '0');
    } else if (c >= 'a' && c <= 'f') {
        *ret = (unsigned) (c - 'a' + 10);
    } else if (c >= 'A' && c <= 'F') {
        *ret = (unsigned) (c - 'A' + 10);
    } else {
        return false;
    }

    return true;
}

int xdg_percent_decode(const char *s, size_t len, char **ret) {
    char *out = NULL;
    char *dst = NULL;
    int r = 0;

    if (s == NULL || ret == NULL) {
        return -EINVAL;
    }

    out = malloc(len + 1);
    if (out == NULL) {
        r = -ENOMEM;
        goto out;
    }

    dst = out;
    for (const char *p = s; p < s + len; ++p) {
        if (*p == '%' && (size_t) (s + len - p) >= 3) {
            unsigned hi = 0;
            unsigned lo = 0;

            if (hex_value(p[1], &hi) && hex_value(p[2], &lo)) {
                unsigned char decoded = (unsigned char) ((hi << 4) | lo);

                if (decoded == '\0') {
                    r = -EINVAL;
                    goto out;
                }

                *dst++ = (char) decoded;
                p += 2;
                continue;
            }
        }

        *dst++ = *p;
    }

    *dst = '\0';
    *ret = out;
    out = NULL;
    r = 0;

out:
    free(out);

    return r;
}
