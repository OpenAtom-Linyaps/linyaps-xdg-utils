// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: LGPL-3.0-or-later

#include <errno.h>

#include "common/log.h"
#include "portal/portal.h"

int xdg_portal_connect(sd_bus **ret) {
    int r = 0;

    if (ret == NULL) {
        return -EINVAL;
    }

    *ret = NULL;

    r = sd_bus_open_user(ret);
    if (r < 0) {
        xdg_log_errno(-r, "failed to connect to session bus");
    }

    return r;
}
