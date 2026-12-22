// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: LGPL-3.0-or-later

#ifndef LINYAPS_XDG_UTILS_PORTAL
#define LINYAPS_XDG_UTILS_PORTAL

#include <systemd/sd-bus.h>

#define XDG_PORTAL_BUS_NAME "org.freedesktop.portal.Desktop"
#define XDG_PORTAL_OBJECT_PATH "/org/freedesktop/portal/desktop"

int xdg_portal_connect(sd_bus **ret);

int xdg_portal_call(sd_bus *bus, sd_bus_message *msg, const char *method);

#endif
