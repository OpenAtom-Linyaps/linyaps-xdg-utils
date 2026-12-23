// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: LGPL-3.0-or-later

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "common/log.h"

void xdg_log_error(const char *fmt, ...) {
    va_list args;

    flockfile(stderr);

    fputs("[Error]: ", stderr);
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);
    fputc('\n', stderr);

    funlockfile(stderr);
}

void xdg_log_errno(int error, const char *fmt, ...) {
    va_list args;

    flockfile(stderr);

    fputs("[Error]: ", stderr);
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);
    fprintf(stderr, ": %s\n", strerror(error));

    funlockfile(stderr);
}
