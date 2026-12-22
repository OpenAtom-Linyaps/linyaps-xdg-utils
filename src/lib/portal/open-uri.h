// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: LGPL-3.0-or-later

#ifndef LINYAPS_XDG_UTILS_PORTAL_OPEN_URI
#define LINYAPS_XDG_UTILS_PORTAL_OPEN_URI

#include <systemd/sd-bus.h>

/*
 * Opens arg through org.freedesktop.portal.OpenURI. Filesystem paths and local
 * file:// URIs are opened with OpenFile, everything else is passed to OpenURI.
 * Returns 0 on success, a negative errno on failure.
 */
int xdg_portal_open_uri(sd_bus *bus, const char *arg);

#endif
