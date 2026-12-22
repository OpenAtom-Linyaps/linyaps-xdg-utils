// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: LGPL-3.0-or-later

#ifndef LINYAPS_XDG_UTILS_COMMON_CLI
#define LINYAPS_XDG_UTILS_COMMON_CLI

/* Exit codes shared by the xdg-utils commands, as documented by xdg-open(1). */
enum {
    XDG_EXIT_SUCCESS = 0,
    XDG_EXIT_SYNTAX = 1,
    XDG_EXIT_FILE_MISSING = 2,
    XDG_EXIT_TOOL_MISSING = 3,
    XDG_EXIT_ACTION_FAILED = 4,
    XDG_EXIT_PERMISSION = 5,
};

/* Maps a negative errno returned by an action to an xdg-utils exit code. */
int xdg_exit_code_from_error(int error);

int xdg_cli_syntax_error(const char *tool, const char *fmt, ...) __attribute__((format(printf, 2, 3)));

int xdg_cli_unexpected_option(const char *tool, const char *option);

int xdg_cli_unexpected_argument(const char *tool, const char *argument);

#endif
