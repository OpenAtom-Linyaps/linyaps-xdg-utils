// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: LGPL-3.0-or-later

#ifndef LINYAPS_XDG_UTILS_PORTAL_EMAIL
#define LINYAPS_XDG_UTILS_PORTAL_EMAIL

#include <stddef.h>
#include <systemd/sd-bus.h>

/* Data passed to org.freedesktop.portal.Email.ComposeEmail. */
struct XdgEmail {
    char **to;
    size_t n_to;
    char **cc;
    size_t n_cc;
    char **bcc;
    size_t n_bcc;
    const char *subject;
    const char *body;
    const int *attachment_fds;
    size_t n_attachment_fds;
};

/*
 * Opens the user's mail composer through org.freedesktop.portal.Email.
 * Returns 0 on success, a negative errno on failure.
 */
int xdg_portal_email(sd_bus *bus, const struct XdgEmail *email);

#endif
