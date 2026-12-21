// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: LGPL-3.0-or-later

#include <errno.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>

#include "common/uri.h"

#define XDG_HOSTNAME_BUFFER_SIZE 256

static bool ascii_is_alpha(unsigned char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

static bool ascii_is_digit(unsigned char c) {
    return c >= '0' && c <= '9';
}

static bool ascii_is_scheme_char(unsigned char c) {
    return ascii_is_alpha(c) || ascii_is_digit(c) || c == '+' || c == '.' || c == '-';
}

static bool has_url_scheme(const char *s) {
    const char *p = s;

    if (!ascii_is_alpha((unsigned char) *p)) {
        return false;
    }

    for (++p; ascii_is_scheme_char((unsigned char) *p); ++p) {
    }

    return *p == ':';
}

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

static int percent_decode(const char *s, size_t len, char **ret) {
    char *out = NULL;
    char *dst = NULL;

    out = malloc(len + 1);
    if (out == NULL) {
        return -ENOMEM;
    }

    dst = out;
    for (const char *p = s; p < s + len; ++p) {
        if (*p == '%' && (size_t) (s + len - p) >= 3) {
            unsigned hi = 0;
            unsigned lo = 0;

            if (hex_value(p[1], &hi) && hex_value(p[2], &lo)) {
                unsigned char decoded = (unsigned char) ((hi << 4) | lo);

                if (decoded == '\0') {
                    free(out);
                    return -EINVAL;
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

    return 0;
}

static bool host_is(const char *host, size_t len, const char *name) {
    size_t name_len = strlen(name);

    return len == name_len && strncasecmp(host, name, len) == 0;
}

static bool is_local_host(const char *host, size_t len) {
    char name[XDG_HOSTNAME_BUFFER_SIZE];

    if (host_is(host, len, "localhost")) {
        return true;
    }

    if (gethostname(name, sizeof(name)) < 0) {
        return false;
    }

    name[sizeof(name) - 1] = '\0';

    return host_is(host, len, name);
}

static const char *file_uri_local_path(const char *uri) {
    const char *rest = uri + 7;
    const char *slash = NULL;

    if (rest[0] == '/') {
        return rest;
    }

    slash = strchr(rest, '/');
    if (slash == NULL) {
        return NULL;
    }

    return is_local_host(rest, (size_t) (slash - rest)) ? slash : NULL;
}

bool xdg_arg_is_local_file(const char *arg) {
    if (arg == NULL || arg[0] == '\0') {
        return false;
    }

    if (strncasecmp(arg, "file://", 7) != 0) {
        return !has_url_scheme(arg);
    }

    return file_uri_local_path(arg) != NULL;
}

int xdg_local_path_from_arg(const char *arg, char **ret_path) {
    const char *path = NULL;
    const char *end = NULL;
    size_t len = 0;

    if (ret_path == NULL) {
        return -EINVAL;
    }

    *ret_path = NULL;

    if (arg == NULL || arg[0] == '\0') {
        return -EINVAL;
    }

    if (strncasecmp(arg, "file://", 7) != 0) {
        if (has_url_scheme(arg)) {
            return -EINVAL;
        }

        *ret_path = strdup(arg);
        return *ret_path != NULL ? 0 : -ENOMEM;
    }

    path = file_uri_local_path(arg);
    if (path == NULL) {
        return -EINVAL;
    }

    end = strpbrk(path, "#?");
    len = end != NULL ? (size_t) (end - path) : strlen(path);

    return percent_decode(path, len, ret_path);
}
