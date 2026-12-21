// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: LGPL-3.0-or-later

#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdlib.h>
#include <systemd/sd-bus.h>
#include <unistd.h>

#include "common/log.h"
#include "common/uri.h"
#include "portal/portal.h"

#define XDG_PORTAL_OPEN_URI_IFACE "org.freedesktop.portal.OpenURI"

static int prepare_local_file(const char *arg, int *ret_fd, char **ret_path) {
    char *path = NULL;
    int fd = -1;
    int r = 0;

    r = xdg_local_path_from_arg(arg, &path);
    if (r < 0) {
        xdg_log_error("invalid local file URI: %s", arg);
        return r;
    }

    fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) {
        r = errno;

        xdg_log_errno(r, "failed to open file %s", path);
        free(path);
        return -r;
    }

    *ret_fd = fd;
    *ret_path = path;

    return 0;
}

static int append_open_arguments(sd_bus_message *msg, bool is_file, int fd, const char *arg) {
    int r = 0;

    r = sd_bus_message_append(msg, "s", "");
    if (r < 0) {
        xdg_log_errno(-r, "failed to append parent window");
        return r;
    }

    if (is_file) {
        r = sd_bus_message_append(msg, "h", fd);
    } else {
        r = sd_bus_message_append(msg, "s", arg);
    }

    if (r < 0) {
        xdg_log_errno(-r, "failed to append %s argument", is_file ? "file descriptor" : "URI");
        return r;
    }

    r = sd_bus_message_open_container(msg, 'a', "{sv}");
    if (r >= 0) {
        r = sd_bus_message_close_container(msg);
    }

    if (r < 0) {
        xdg_log_errno(-r, "failed to append options");
    }

    return r;
}

static int call_open_method(sd_bus *bus, sd_bus_message *msg, const char *method) {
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

int xdg_portal_open_uri(sd_bus *bus, const char *arg) {
    sd_bus_message *msg = NULL;
    char *local_path = NULL;
    const char *method = NULL;
    bool is_file = false;
    int fd = -1;
    int r = 0;

    is_file = xdg_arg_is_local_file(arg);
    method = is_file ? "OpenFile" : "OpenURI";

    if (is_file) {
        r = prepare_local_file(arg, &fd, &local_path);
        if (r < 0) {
            return r;
        }
    }

    r = sd_bus_message_new_method_call(
            bus, &msg, XDG_PORTAL_BUS_NAME, XDG_PORTAL_OBJECT_PATH, XDG_PORTAL_OPEN_URI_IFACE, method);
    if (r < 0) {
        xdg_log_errno(-r, "failed to create %s call", method);
        goto out;
    }

    r = append_open_arguments(msg, is_file, fd, arg);
    if (r < 0) {
        goto out;
    }

    r = call_open_method(bus, msg, method);

out:
    if (fd >= 0) {
        close(fd);
    }

    free(local_path);
    sd_bus_message_unref(msg);

    return r < 0 ? r : 0;
}
