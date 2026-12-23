// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: LGPL-3.0-or-later

#include <errno.h>
#include <fcntl.h>
#include <getopt.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

#include "common/cli.h"
#include "common/log.h"
#include "common/mailto.h"
#include "common/uri.h"
#include "config.h"
#include "portal/email.h"
#include "portal/open-uri.h"
#include "portal/portal.h"

#ifndef TOOL_NAME
#error "TOOL_NAME must be defined by the build system"
#endif

enum {
    XDG_EMAIL_OPT_UTF8 = 0x100,
    XDG_EMAIL_OPT_TO,
    XDG_EMAIL_OPT_CC,
    XDG_EMAIL_OPT_BCC,
    XDG_EMAIL_OPT_SUBJECT,
    XDG_EMAIL_OPT_BODY,
    XDG_EMAIL_OPT_ATTACH,
};

static void print_help(void) {
    fprintf(stdout,
            "%s - command line tool for sending mail using the user's preferred e-mail composer\n\n"
            "Synopsis\n\n"
            "%s [--utf8] [--to address] [--cc address] [--bcc address] [--subject text] "
            "[--body text] [--attach file] [mailto-uri | address(es)]\n\n"
            "%s { --help | --manual | --version }\n",
            TOOL_NAME,
            TOOL_NAME,
            TOOL_NAME);
}

static bool arg_is_mailto_uri(const char *arg) {
    return strncasecmp(arg, "mailto:", 7) == 0;
}

struct fd_list {
    int *fds;
    size_t len;
    size_t cap;
};

static int fd_list_reserve(struct fd_list *list, size_t n) {
    int *fds = NULL;
    size_t cap = 0;

    if (n <= list->cap) {
        return 0;
    }

    cap = list->cap > 0 ? list->cap : 8;
    while (cap < n) {
        cap *= 2;
    }

    fds = realloc(list->fds, cap * sizeof(int));
    if (fds == NULL) {
        return -ENOMEM;
    }

    list->fds = fds;
    list->cap = cap;

    return 0;
}

static int fd_list_push(struct fd_list *list, int fd) {
    int r = fd_list_reserve(list, list->len + 1);

    if (r < 0) {
        return r;
    }

    list->fds[list->len++] = fd;

    return 0;
}

static void fd_list_close(struct fd_list *list) {
    for (size_t i = 0; i < list->len; ++i) {
        close(list->fds[i]);
    }

    free(list->fds);
}

static int open_attachment(const char *arg, int *ret_fd) {
    char *path = NULL;
    struct stat st;
    int fd = -1;
    int r = 0;

    r = xdg_local_path_from_arg(arg, &path);
    if (r < 0) {
        if (r == -ENOMEM) {
            xdg_log_errno(-r, "failed to resolve attachment path for %s", arg);
            goto out;
        }

        xdg_log_error("attachment '%s' does not exist", arg);
        r = -ENOENT;
        goto out;
    }

    fd = open(path, O_RDONLY | O_CLOEXEC | O_NONBLOCK);
    if (fd < 0) {
        r = -errno;
        xdg_log_errno(-r, "failed to open attachment %s", arg);
        goto out;
    }

    if (fstat(fd, &st) < 0) {
        r = -errno;
        xdg_log_errno(-r, "failed to stat attachment %s", arg);
        goto out;
    }

    if (!S_ISREG(st.st_mode)) {
        xdg_log_error("attachment is not a regular file: %s", arg);
        r = -ENOENT;
        goto out;
    }

    *ret_fd = fd;
    fd = -1;
    r = 0;

out:
    if (fd >= 0) {
        close(fd);
    }

    free(path);

    return r;
}

int main(int argc, char **argv) {
    static const struct option long_options[] = {
        {    "help",       no_argument, NULL,                   'h' },
        {  "manual",       no_argument, NULL,                   'm' },
        { "version",       no_argument, NULL,                   'v' },
        {    "utf8",       no_argument, NULL,    XDG_EMAIL_OPT_UTF8 },
        {      "to", required_argument, NULL,      XDG_EMAIL_OPT_TO },
        {      "cc", required_argument, NULL,      XDG_EMAIL_OPT_CC },
        {     "bcc", required_argument, NULL,     XDG_EMAIL_OPT_BCC },
        { "subject", required_argument, NULL, XDG_EMAIL_OPT_SUBJECT },
        {    "body", required_argument, NULL,    XDG_EMAIL_OPT_BODY },
        {  "attach", required_argument, NULL,  XDG_EMAIL_OPT_ATTACH },
        {      NULL,                 0, NULL,                     0 },
    };

    struct XdgMailto mailto;
    struct XdgEmail email = { 0 };
    struct fd_list attachments = { 0 };
    sd_bus *bus = NULL;
    bool have_compose_option = false;
    bool single_mailto = false;
    int exit_code = XDG_EXIT_SUCCESS;
    int opt_idx = 0;
    int opt = 0;
    int r = 0;

    xdg_mailto_init(&mailto);
    opterr = 0;

    while ((opt = getopt_long(argc, argv, ":", long_options, &opt_idx)) != -1) {
        r = 0;

        switch (opt) {
        case 'h':
        case 'm':
            print_help();
            exit_code = XDG_EXIT_SUCCESS;
            goto out;
        case 'v':
            fprintf(stdout, "%s %s\n", TOOL_NAME, PROJECT_VERSION);
            exit_code = XDG_EXIT_SUCCESS;
            goto out;
        case XDG_EMAIL_OPT_UTF8:
            // Arguments are handed to the portal as UTF-8, keep accepting the
            // legacy flag for command-line compatibility.
            break;
        case XDG_EMAIL_OPT_TO:
            have_compose_option = true;
            r = xdg_mailto_add(&mailto, XDG_MAILTO_TO, optarg);
            break;
        case XDG_EMAIL_OPT_CC:
            have_compose_option = true;
            r = xdg_mailto_add(&mailto, XDG_MAILTO_CC, optarg);
            break;
        case XDG_EMAIL_OPT_BCC:
            have_compose_option = true;
            r = xdg_mailto_add(&mailto, XDG_MAILTO_BCC, optarg);
            break;
        case XDG_EMAIL_OPT_SUBJECT:
            have_compose_option = true;
            r = xdg_mailto_set_subject(&mailto, optarg);
            break;
        case XDG_EMAIL_OPT_BODY:
            have_compose_option = true;
            r = xdg_mailto_set_body(&mailto, optarg);
            break;
        case XDG_EMAIL_OPT_ATTACH:
            have_compose_option = true;
            r = xdg_mailto_add(&mailto, XDG_MAILTO_ATTACH, optarg);
            break;
        case ':':
            exit_code = xdg_cli_syntax_error(TOOL_NAME, "option '%s' requires an argument", argv[optind - 1]);
            goto out;
        case '?':
        default: exit_code = xdg_cli_unexpected_option(TOOL_NAME, argv[optind - 1]); goto out;
        }

        if (r < 0) {
            xdg_log_errno(-r, "failed to store e-mail option");
            exit_code = xdg_exit_code_from_error(r);
            goto out;
        }
    }

    /*
     * A single mailto: URI with no other compose options is forwarded to
     * OpenURI as-is, preserving the full generality of RFC 6068.
     */
    single_mailto = !have_compose_option && argc - optind == 1 && arg_is_mailto_uri(argv[optind]);

    if (!single_mailto) {
        for (int i = optind; i < argc; ++i) {
            const char *arg = argv[i];

            if (arg_is_mailto_uri(arg)) {
                r = xdg_mailto_parse(&mailto, arg);
                if (r < 0) {
                    exit_code = r == -ENOMEM ? XDG_EXIT_ACTION_FAILED :
                                               xdg_cli_syntax_error(TOOL_NAME, "invalid mailto URI '%s'", arg);
                    goto out;
                }
            } else if (strchr(arg, '@') == NULL) {
                exit_code = xdg_cli_unexpected_argument(TOOL_NAME, arg);
                goto out;
            } else {
                r = xdg_mailto_add(&mailto, XDG_MAILTO_TO, arg);
                if (r < 0) {
                    xdg_log_errno(-r, "failed to store recipient");
                    exit_code = xdg_exit_code_from_error(r);
                    goto out;
                }
            }
        }

        r = fd_list_reserve(&attachments, mailto.attach.len);
        if (r < 0) {
            exit_code = XDG_EXIT_ACTION_FAILED;
            goto out;
        }

        for (size_t i = 0; i < mailto.attach.len; ++i) {
            int fd = -1;

            r = open_attachment(mailto.attach.items[i], &fd);
            if (r < 0) {
                exit_code = xdg_exit_code_from_error(r);
                goto out;
            }

            r = fd_list_push(&attachments, fd);
            if (r < 0) {
                close(fd);
                exit_code = XDG_EXIT_ACTION_FAILED;
                goto out;
            }
        }
    }

    r = xdg_portal_connect(&bus);
    if (r < 0) {
        exit_code = XDG_EXIT_TOOL_MISSING;
        goto out;
    }

    if (single_mailto) {
        r = xdg_portal_open_uri(bus, argv[optind]);
    } else {
        email.to = mailto.to.items;
        email.n_to = mailto.to.len;
        email.cc = mailto.cc.items;
        email.n_cc = mailto.cc.len;
        email.bcc = mailto.bcc.items;
        email.n_bcc = mailto.bcc.len;
        email.subject = mailto.subject;
        email.body = mailto.body;
        email.attachment_fds = attachments.fds;
        email.n_attachment_fds = attachments.len;

        r = xdg_portal_email(bus, &email);
    }

    if (r < 0) {
        exit_code = xdg_exit_code_from_error(r);
    }

out:
    fd_list_close(&attachments);
    sd_bus_unref(bus);
    xdg_mailto_done(&mailto);

    return exit_code;
}
