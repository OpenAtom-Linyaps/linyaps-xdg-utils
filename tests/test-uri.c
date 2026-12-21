// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: LGPL-3.0-or-later

#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "common/uri.h"

static int failures;

static void check_local(const char *arg, bool expected) {
    bool actual = xdg_arg_is_local_file(arg);

    if (actual != expected) {
        fprintf(stderr,
                "xdg_arg_is_local_file(%s): got %d, expected %d\n",
                arg != NULL ? arg : "(null)",
                (int) actual,
                (int) expected);
        failures++;
    }
}

static void check_path(const char *arg, const char *expected) {
    char *path = NULL;
    int r = xdg_local_path_from_arg(arg, &path);

    if (r != 0) {
        fprintf(stderr, "xdg_local_path_from_arg(%s): unexpected error %d\n", arg, r);
        failures++;
    } else if (path == NULL || strcmp(path, expected) != 0) {
        fprintf(stderr,
                "xdg_local_path_from_arg(%s): got %s, expected %s\n",
                arg,
                path != NULL ? path : "(null)",
                expected);
        failures++;
    }

    free(path);
}

static void check_path_error(const char *arg, int expected_error) {
    char *path = NULL;
    int r = xdg_local_path_from_arg(arg, &path);

    if (r != expected_error || path != NULL) {
        fprintf(stderr,
                "xdg_local_path_from_arg(%s): got (error=%d, path=%s), expected error=%d\n",
                arg != NULL ? arg : "(null)",
                r,
                path != NULL ? path : "(null)",
                expected_error);
        failures++;
    }

    free(path);
}

static void check_hostname_uri(void) {
    char host[256];
    char uri[512];
    int n = 0;

    if (gethostname(host, sizeof(host)) < 0) {
        return;
    }

    host[sizeof(host) - 1] = '\0';

    if (strcmp(host, "localhost") == 0) {
        return;
    }

    n = snprintf(uri, sizeof(uri), "file://%s/tmp/foo", host);
    if (n < 0 || (size_t) n >= sizeof(uri)) {
        return;
    }

    check_local(uri, true);
    check_path(uri, "/tmp/foo");
}

int main(void) {
    check_local(NULL, false);
    check_local("", false);
    check_local("/tmp/foo", true);
    check_local("relative/path", true);
    check_local("./relative/path", true);
    check_local("2:30pm.mp3", true);
    check_local("notes:2026.txt", false);
    check_local("www.example.com", true);
    check_local("file:///tmp/foo", true);
    check_local("file://localhost/tmp/foo", true);
    check_local("FILE:///tmp/foo", true);
    check_local("file://example.com/tmp/foo", false);
    check_local("file:/tmp/foo", false);
    check_local("https://example.com/", false);
    check_local("mailto:user@example.com", false);

    check_path("/tmp/foo", "/tmp/foo");
    check_path("relative/path", "relative/path");
    check_path("file:///tmp/foo%20bar", "/tmp/foo bar");
    check_path("file:///tmp/foo%zzbar", "/tmp/foo%zzbar");
    check_path("file:///tmp/foo%2", "/tmp/foo%2");
    check_path("file:///tmp/foo.pdf#page=3", "/tmp/foo.pdf");
    check_path("file:///tmp/foo?x=1", "/tmp/foo");
    check_path("file:///tmp/foo#a?b", "/tmp/foo");
    check_path("file:///tmp/a%23b", "/tmp/a#b");
    check_path("file:///tmp/a%3Fb", "/tmp/a?b");
    check_path("file://localhost/tmp/foo", "/tmp/foo");

    check_path_error(NULL, -EINVAL);
    check_path_error("", -EINVAL);
    check_path_error("file:///tmp/foo%00bar", -EINVAL);
    check_path_error("file://example.com/tmp/foo", -EINVAL);
    check_path_error("https://example.com/", -EINVAL);

    check_hostname_uri();

    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
