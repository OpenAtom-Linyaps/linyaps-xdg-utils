// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: LGPL-3.0-or-later

#ifndef LINYAPS_XDG_UTILS_COMMON_STRV
#define LINYAPS_XDG_UTILS_COMMON_STRV

#include <stddef.h>

struct xdg_strv {
    char **items;
    size_t len;
    size_t cap;
};

void xdg_strv_init(struct xdg_strv *v);

void xdg_strv_done(struct xdg_strv *v);

/* Ensures space for at least n items without changing len. */
int xdg_strv_reserve(struct xdg_strv *v, size_t n);

int xdg_strv_push(struct xdg_strv *v, const char *s);

#endif
