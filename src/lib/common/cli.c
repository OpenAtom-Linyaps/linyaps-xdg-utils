// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: LGPL-3.0-or-later

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>

#include "common/cli.h"

int xdg_exit_code_from_error(int error) {
    switch (error) {
    case -ENOENT: return XDG_EXIT_FILE_MISSING;
    case -EACCES:
    case -EPERM: return XDG_EXIT_PERMISSION;
    default: return XDG_EXIT_ACTION_FAILED;
    }
}

int xdg_cli_syntax_error(const char *tool, const char *fmt, ...) {
    va_list args;

    fprintf(stderr, "%s: ", tool);
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);
    fputc('\n', stderr);
    fprintf(stderr, "Try '%s --help' for more information.\n", tool);

    return XDG_EXIT_SYNTAX;
}

int xdg_cli_unexpected_option(const char *tool, const char *option) {
    return xdg_cli_syntax_error(tool, "unexpected option '%s'", option);
}

int xdg_cli_unexpected_argument(const char *tool, const char *argument) {
    return xdg_cli_syntax_error(tool, "unexpected argument '%s'", argument);
}
