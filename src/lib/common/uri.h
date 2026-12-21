// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: LGPL-3.0-or-later

#ifndef LINYAPS_XDG_UTILS_COMMON_URI
#define LINYAPS_XDG_UTILS_COMMON_URI

#include <stdbool.h>

bool xdg_arg_is_local_file(const char *arg);

int xdg_local_path_from_arg(const char *arg, char **ret_path);

#endif
