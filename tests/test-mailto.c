// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: LGPL-3.0-or-later

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common/mailto.h"

static int failures;

static void check_string(const char *what, const char *got, const char *expected) {
    if (got == NULL || strcmp(got, expected) != 0) {
        fprintf(stderr, "%s: got %s, expected %s\n", what, got != NULL ? got : "(null)", expected);
        failures++;
    }
}

static void check_count(const char *what, size_t got, size_t expected) {
    if (got != expected) {
        fprintf(stderr, "%s: got %zu, expected %zu\n", what, got, expected);
        failures++;
    }
}

static void parse(struct XdgMailto *mailto, const char *uri) {
    int r = xdg_mailto_parse(mailto, uri);

    if (r < 0) {
        fprintf(stderr, "xdg_mailto_parse(%s): unexpected error %d\n", uri, r);
        failures++;
    }
}

static void test_to_list(void) {
    struct XdgMailto mailto;

    xdg_mailto_init(&mailto);
    parse(&mailto, "mailto:a@b.com,c@d.com");
    check_count("to count", mailto.to.len, 2);
    if (mailto.to.len == 2) {
        check_string("to[0]", mailto.to.items[0], "a@b.com");
        check_string("to[1]", mailto.to.items[1], "c@d.com");
    }

    xdg_mailto_done(&mailto);

    xdg_mailto_init(&mailto);
    parse(&mailto, "mailto:a%2Cb@c.com");
    check_count("encoded comma count", mailto.to.len, 1);
    if (mailto.to.len == 1) {
        check_string("encoded comma", mailto.to.items[0], "a,b@c.com");
    }

    xdg_mailto_done(&mailto);
}

static void test_fields(void) {
    struct XdgMailto mailto;

    xdg_mailto_init(&mailto);
    parse(&mailto,
          "mailto:a@b.com?subject=Hello%20World&cc=c@d.com&cc=e@f.com&bcc=g@h.com"
          "&body=line%201%0D%0Aline%202&attach=/tmp/a%20b.txt&attachment=file:///tmp/c.txt");
    check_count("cc count", mailto.cc.len, 2);
    check_count("bcc count", mailto.bcc.len, 1);
    check_count("attach count", mailto.attach.len, 2);
    check_string("subject", mailto.subject, "Hello World");
    check_string("body", mailto.body, "line 1\r\nline 2");

    if (mailto.cc.len == 2) {
        check_string("cc[0]", mailto.cc.items[0], "c@d.com");
        check_string("cc[1]", mailto.cc.items[1], "e@f.com");
    }

    if (mailto.bcc.len == 1) {
        check_string("bcc[0]", mailto.bcc.items[0], "g@h.com");
    }

    if (mailto.attach.len == 2) {
        check_string("attach[0]", mailto.attach.items[0], "/tmp/a b.txt");
        check_string("attach[1]", mailto.attach.items[1], "file:///tmp/c.txt");
    }
    xdg_mailto_done(&mailto);

    xdg_mailto_init(&mailto);
    parse(&mailto, "mailto:a@b.com?attach=/tmp/a%2Cb.txt&attach=/tmp/c,d.txt");
    check_count("attach comma count", mailto.attach.len, 2);
    if (mailto.attach.len == 2) {
        check_string("attach comma[0]", mailto.attach.items[0], "/tmp/a,b.txt");
        check_string("attach comma[1]", mailto.attach.items[1], "/tmp/c,d.txt");
    }
    xdg_mailto_done(&mailto);

    /* Address query values are still comma separated. */
    xdg_mailto_init(&mailto);
    parse(&mailto, "mailto:a@b.com?cc=c@d.com,e@f.com");
    check_count("cc comma count", mailto.cc.len, 2);
    if (mailto.cc.len == 2) {
        check_string("cc comma[0]", mailto.cc.items[0], "c@d.com");
        check_string("cc comma[1]", mailto.cc.items[1], "e@f.com");
    }
    xdg_mailto_done(&mailto);
}

static void test_query_recipients(void) {
    struct XdgMailto mailto;

    xdg_mailto_init(&mailto);
    parse(&mailto, "mailto:a@b.com?to=c@d.com,e@f.com&unknown=value");
    check_count("query to count", mailto.to.len, 3);
    if (mailto.to.len == 3) {
        check_string("query to[0]", mailto.to.items[0], "a@b.com");
        check_string("query to[1]", mailto.to.items[1], "c@d.com");
        check_string("query to[2]", mailto.to.items[2], "e@f.com");
    }
    xdg_mailto_done(&mailto);

    xdg_mailto_init(&mailto);
    parse(&mailto, "mailto:?subject=first&subject=second");
    check_string("last subject wins", mailto.subject, "second");
    xdg_mailto_done(&mailto);
}

static void test_collector(void) {
    struct XdgMailto mailto;

    xdg_mailto_init(&mailto);
    if (xdg_mailto_add(&mailto, XDG_MAILTO_TO, "a@b.com") < 0
        || xdg_mailto_add(&mailto, XDG_MAILTO_CC, "c@d.com") < 0
        || xdg_mailto_add(&mailto, XDG_MAILTO_BCC, "e@f.com") < 0
        || xdg_mailto_add(&mailto, XDG_MAILTO_ATTACH, "/tmp/a.txt") < 0
        || xdg_mailto_set_subject(&mailto, "subject") < 0 || xdg_mailto_set_body(&mailto, "body") < 0) {
        fprintf(stderr, "collector helpers failed\n");
        failures++;
    }

    check_count("collector to count", mailto.to.len, 1);
    check_count("collector cc count", mailto.cc.len, 1);
    check_count("collector bcc count", mailto.bcc.len, 1);
    check_count("collector attach count", mailto.attach.len, 1);
    check_string("collector subject", mailto.subject, "subject");
    check_string("collector body", mailto.body, "body");

    if (xdg_mailto_set_subject(&mailto, "replaced") < 0) {
        fprintf(stderr, "replacing subject failed\n");
        failures++;
    }

    check_string("replaced subject", mailto.subject, "replaced");

    xdg_mailto_done(&mailto);
    check_count("done resets to count", mailto.to.len, 0);
}

static void test_rfc_details(void) {
    struct XdgMailto mailto;

    xdg_mailto_init(&mailto);
    parse(&mailto, "mailto:a@b.com?subject=Hello#fragment");
    check_string("fragment subject", mailto.subject, "Hello");
    xdg_mailto_done(&mailto);

    xdg_mailto_init(&mailto);
    parse(&mailto, "mailto:a@b.com#fragment");
    check_count("fragment to count", mailto.to.len, 1);
    if (mailto.to.len == 1) {
        check_string("fragment to", mailto.to.items[0], "a@b.com");
    }
    xdg_mailto_done(&mailto);

    xdg_mailto_init(&mailto);
    parse(&mailto, "mailto:a@b.com?subject=Hello%23World");
    check_string("escaped hash subject", mailto.subject, "Hello#World");
    xdg_mailto_done(&mailto);

    xdg_mailto_init(&mailto);
    parse(&mailto, "mailto:a@b.com?%73ubject=Hi&%63c=c@d.com");
    check_string("encoded header name subject", mailto.subject, "Hi");
    check_count("encoded header name cc count", mailto.cc.len, 1);
    if (mailto.cc.len == 1) {
        check_string("encoded header name cc", mailto.cc.items[0], "c@d.com");
    }

    xdg_mailto_done(&mailto);

    xdg_mailto_init(&mailto);
    parse(&mailto, "mailto:a@b.com?SUBJECT=Upper");
    check_string("uppercase header name", mailto.subject, "Upper");
    xdg_mailto_done(&mailto);
}

static void test_errors(void) {
    struct XdgMailto mailto;
    int r = 0;

    xdg_mailto_init(&mailto);
    r = xdg_mailto_parse(&mailto, "http://example.com/");
    if (r != -EINVAL) {
        fprintf(stderr, "non-mailto parse error: got %d, expected %d\n", r, -EINVAL);
        failures++;
    }

    r = xdg_mailto_parse(&mailto, "mailto:a@b.com?subject=x%00y");
    if (r != -EINVAL) {
        fprintf(stderr, "NUL parse error: got %d, expected %d\n", r, -EINVAL);
        failures++;
    }

    xdg_mailto_done(&mailto);
}

int main(void) {
    test_to_list();
    test_fields();
    test_query_recipients();
    test_collector();
    test_rfc_details();
    test_errors();

    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
