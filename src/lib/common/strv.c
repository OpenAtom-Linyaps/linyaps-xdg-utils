// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: LGPL-3.0-or-later

#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "common/strv.h"

#define XDG_STRV_MIN_CAPACITY 8

void xdg_strv_init(struct xdg_strv *v) {
    if (v == NULL) {
        return;
    }

    memset(v, 0, sizeof(*v));
}

void xdg_strv_done(struct xdg_strv *v) {
    if (v == NULL) {
        return;
    }

    for (size_t i = 0; i < v->len; ++i) {
        free(v->items[i]);
    }

    free(v->items);
    memset(v, 0, sizeof(*v));
}

int xdg_strv_reserve(struct xdg_strv *v, size_t n) {
    char **items = NULL;
    size_t cap = 0;

    if (v == NULL) {
        return -EINVAL;
    }

    if (n <= v->cap) {
        return 0;
    }

    cap = v->cap > 0 ? v->cap : XDG_STRV_MIN_CAPACITY;
    while (cap < n) {
        cap *= 2;
    }

    items = realloc(v->items, cap * sizeof(char *));
    if (items == NULL) {
        return -ENOMEM;
    }

    v->items = items;
    v->cap = cap;

    return 0;
}

int xdg_strv_push(struct xdg_strv *v, const char *s) {
    char *copy = NULL;
    int r = 0;

    if (v == NULL || s == NULL) {
        return -EINVAL;
    }

    copy = strdup(s);
    if (copy == NULL) {
        r = -ENOMEM;
        goto out;
    }

    r = xdg_strv_reserve(v, v->len + 1);
    if (r < 0) {
        goto out;
    }

    v->items[v->len++] = copy;
    copy = NULL;
    r = 0;

out:
    free(copy);

    return r;
}
