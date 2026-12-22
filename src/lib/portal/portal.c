// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: LGPL-3.0-or-later

#include <errno.h>
#include <systemd/sd-bus.h>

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

int xdg_portal_call(sd_bus *bus, sd_bus_message *msg, const char *method) {
    sd_bus_error bus_err = SD_BUS_ERROR_NULL;
    sd_bus_message *reply = NULL;
    int r = 0;

    r = sd_bus_call(bus, msg, 0, &bus_err, &reply);
    if (r < 0) {
        if (bus_err.message != NULL) {
            xdg_log_error("%s call failed: %s", method, bus_err.message);
        } else {
            xdg_log_errno(-r, "%s call failed", method);
        }
    }

    sd_bus_message_unref(reply);
    sd_bus_error_free(&bus_err);

    return r;
}
