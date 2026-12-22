// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: LGPL-3.0-or-later

#include <getopt.h>
#include <stdio.h>

#include "common/cli.h"
#include "config.h"
#include "portal/open-uri.h"
#include "portal/portal.h"

#ifndef TOOL_NAME
#error "TOOL_NAME must be defined by the build system"
#endif

static void print_help(void) {
    fprintf(stdout,
            "%s - opens a file or URL through xdg desktop portal in the user's "
            "preferred application\n\nSynopsis\n\n"
            "%s { file | URL }\n\n"
            "%s { --help | --manual | --version }\n",
            TOOL_NAME,
            TOOL_NAME,
            TOOL_NAME);
}

int main(int argc, char **argv) {
    static const struct option long_options[] = {
        {    "help", no_argument, NULL, 'h' },
        {  "manual", no_argument, NULL, 'm' },
        { "version", no_argument, NULL, 'v' },
        {      NULL,           0, NULL,   0 },
    };

    const char *arg = NULL;
    sd_bus *bus = NULL;
    int exit_code = XDG_EXIT_SUCCESS;
    int opt_idx = 0;
    int opt = 0;
    int r = 0;

    opterr = 0;

    while ((opt = getopt_long(argc, argv, "", long_options, &opt_idx)) != -1) {
        switch (opt) {
        case 'h':
        case 'm': print_help(); return XDG_EXIT_SUCCESS;
        case 'v': fprintf(stdout, "%s %s\n", TOOL_NAME, PROJECT_VERSION); return XDG_EXIT_SUCCESS;
        case '?':
        default: return xdg_cli_unexpected_option(TOOL_NAME, argv[optind - 1]);
        }
    }

    if (optind >= argc) {
        print_help();
        return XDG_EXIT_SYNTAX;
    }

    if (argc - optind > 1) {
        return xdg_cli_unexpected_argument(TOOL_NAME, argv[optind + 1]);
    }

    arg = argv[optind];

    r = xdg_portal_connect(&bus);
    if (r < 0) {
        exit_code = XDG_EXIT_TOOL_MISSING;
        goto out;
    }

    r = xdg_portal_open_uri(bus, arg);
    if (r < 0) {
        exit_code = xdg_exit_code_from_error(r);
    }

out:
    sd_bus_unref(bus);
    return exit_code;
}
