// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: LGPL-3.0-or-later

#ifndef LINYAPS_XDG_UTILS_COMMON_PERCENT
#define LINYAPS_XDG_UTILS_COMMON_PERCENT

#include <stddef.h>

/*
 * Decodes %XX escapes in s[0..len). Invalid escapes are copied verbatim.
 * On success returns 0 and stores a newly allocated string in *ret.
 * Returns -ENOMEM on allocation failure and -EINVAL if the decoded value
 * would contain an embedded NUL byte.
 */
int xdg_percent_decode(const char *s, size_t len, char **ret);

#endif
