// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: LGPL-3.0-or-later

#ifndef LINYAPS_XDG_UTILS_COMMON_MAILTO
#define LINYAPS_XDG_UTILS_COMMON_MAILTO

#include "common/strv.h"

enum xdg_mailto_field {
    XDG_MAILTO_TO,
    XDG_MAILTO_CC,
    XDG_MAILTO_BCC,
    XDG_MAILTO_ATTACH,
};

struct XdgMailto {
    struct xdg_strv to;
    struct xdg_strv cc;
    struct xdg_strv bcc;
    struct xdg_strv attach;
    char *subject;
    char *body;
};

void xdg_mailto_init(struct XdgMailto *mailto);

void xdg_mailto_done(struct XdgMailto *mailto);

int xdg_mailto_add(struct XdgMailto *mailto, enum xdg_mailto_field field, const char *value);

int xdg_mailto_set_subject(struct XdgMailto *mailto, const char *subject);

int xdg_mailto_set_body(struct XdgMailto *mailto, const char *body);

/*
 * Parses an RFC 6068 mailto: URI and merges its recipients, subject, body and
 * attachment fields into mailto. Unknown query keys are ignored.
 * more details: https://www.rfc-editor.org/info/rfc6068/
 */
int xdg_mailto_parse(struct XdgMailto *mailto, const char *uri);

#endif
