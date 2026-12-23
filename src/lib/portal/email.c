// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: LGPL-3.0-or-later

#include <errno.h>
#include <systemd/sd-bus.h>

#include "common/log.h"
#include "portal/email.h"
#include "portal/portal.h"

#define XDG_PORTAL_EMAIL_IFACE "org.freedesktop.portal.Email"

static int append_string_option(sd_bus_message *msg, const char *key, const char *value) {
    int r = 0;

    if (value == NULL) {
        return 0;
    }

    r = sd_bus_message_open_container(msg, 'e', "sv");
    if (r < 0) {
        return r;
    }

    r = sd_bus_message_append(msg, "s", key);
    if (r < 0) {
        return r;
    }

    r = sd_bus_message_open_container(msg, 'v', "s");
    if (r < 0) {
        return r;
    }

    r = sd_bus_message_append(msg, "s", value);
    if (r < 0) {
        return r;
    }

    r = sd_bus_message_close_container(msg);
    if (r < 0) {
        return r;
    }

    return sd_bus_message_close_container(msg);
}

static int append_string_array_option(sd_bus_message *msg, const char *key, char **values, size_t n) {
    int r = 0;

    if (n == 0) {
        return 0;
    }

    r = sd_bus_message_open_container(msg, 'e', "sv");
    if (r < 0) {
        return r;
    }

    r = sd_bus_message_append(msg, "s", key);
    if (r < 0) {
        return r;
    }

    r = sd_bus_message_open_container(msg, 'v', "as");
    if (r < 0) {
        return r;
    }

    r = sd_bus_message_open_container(msg, 'a', "s");
    if (r < 0) {
        return r;
    }

    for (size_t i = 0; i < n; ++i) {
        r = sd_bus_message_append(msg, "s", values[i]);
        if (r < 0) {
            return r;
        }
    }

    r = sd_bus_message_close_container(msg);
    if (r < 0) {
        return r;
    }

    r = sd_bus_message_close_container(msg);
    if (r < 0) {
        return r;
    }

    return sd_bus_message_close_container(msg);
}

static int append_fd_array_option(sd_bus_message *msg, const char *key, const int *fds, size_t n) {
    int r = 0;

    if (n == 0) {
        return 0;
    }

    r = sd_bus_message_open_container(msg, 'e', "sv");
    if (r < 0) {
        return r;
    }

    r = sd_bus_message_append(msg, "s", key);
    if (r < 0) {
        return r;
    }

    r = sd_bus_message_open_container(msg, 'v', "ah");
    if (r < 0) {
        return r;
    }

    r = sd_bus_message_open_container(msg, 'a', "h");
    if (r < 0) {
        return r;
    }

    for (size_t i = 0; i < n; ++i) {
        r = sd_bus_message_append(msg, "h", fds[i]);
        if (r < 0) {
            return r;
        }
    }

    r = sd_bus_message_close_container(msg);
    if (r < 0) {
        return r;
    }

    r = sd_bus_message_close_container(msg);
    if (r < 0) {
        return r;
    }

    return sd_bus_message_close_container(msg);
}

static int append_email_options(sd_bus_message *msg, const struct XdgEmail *email) {
    int r = 0;

    if (email->n_to > 0) {
        r = append_string_option(msg, "address", email->to[0]);
        if (r < 0) {
            return r;
        }
    }

    if (email->n_to > 1) {
        r = append_string_array_option(msg, "addresses", email->to + 1, email->n_to - 1);
        if (r < 0) {
            return r;
        }
    }

    r = append_string_array_option(msg, "cc", email->cc, email->n_cc);
    if (r < 0) {
        return r;
    }

    r = append_string_array_option(msg, "bcc", email->bcc, email->n_bcc);
    if (r < 0) {
        return r;
    }

    r = append_string_option(msg, "subject", email->subject);
    if (r < 0) {
        return r;
    }

    r = append_string_option(msg, "body", email->body);
    if (r < 0) {
        return r;
    }

    return append_fd_array_option(msg, "attachment_fds", email->attachment_fds, email->n_attachment_fds);
}

int xdg_portal_email(sd_bus *bus, const struct XdgEmail *email) {
    sd_bus_message *msg = NULL;
    int r = 0;

    if (bus == NULL || email == NULL) {
        return -EINVAL;
    }

    r = sd_bus_message_new_method_call(
            bus, &msg, XDG_PORTAL_BUS_NAME, XDG_PORTAL_OBJECT_PATH, XDG_PORTAL_EMAIL_IFACE, "ComposeEmail");
    if (r < 0) {
        xdg_log_errno(-r, "failed to create ComposeEmail call");
        return r;
    }

    r = sd_bus_message_append(msg, "s", "");
    if (r < 0) {
        xdg_log_errno(-r, "failed to append parent window");
        goto out;
    }

    r = sd_bus_message_open_container(msg, 'a', "{sv}");
    if (r < 0) {
        xdg_log_errno(-r, "failed to open ComposeEmail options");
        goto out;
    }

    r = append_email_options(msg, email);
    if (r < 0) {
        xdg_log_errno(-r, "failed to append ComposeEmail options");
        goto out;
    }

    r = sd_bus_message_close_container(msg);
    if (r < 0) {
        xdg_log_errno(-r, "failed to close ComposeEmail options");
        goto out;
    }

    r = xdg_portal_call(bus, msg, "ComposeEmail");

out:
    sd_bus_message_unref(msg);

    return r < 0 ? r : 0;
}
