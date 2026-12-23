// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: LGPL-3.0-or-later

#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "common/mailto.h"
#include "common/percent.h"

void xdg_mailto_init(struct XdgMailto *mailto) {
    if (mailto == NULL) {
        return;
    }

    memset(mailto, 0, sizeof(*mailto));
}

void xdg_mailto_done(struct XdgMailto *mailto) {
    if (mailto == NULL) {
        return;
    }

    xdg_strv_done(&mailto->to);
    xdg_strv_done(&mailto->cc);
    xdg_strv_done(&mailto->bcc);
    xdg_strv_done(&mailto->attach);
    free(mailto->subject);
    free(mailto->body);
    memset(mailto, 0, sizeof(*mailto));
}

static struct xdg_strv *field_strv(struct XdgMailto *mailto, enum xdg_mailto_field field) {
    switch (field) {
    case XDG_MAILTO_TO: return &mailto->to;
    case XDG_MAILTO_CC: return &mailto->cc;
    case XDG_MAILTO_BCC: return &mailto->bcc;
    case XDG_MAILTO_ATTACH: return &mailto->attach;
    default: return NULL;
    }
}

int xdg_mailto_add(struct XdgMailto *mailto, enum xdg_mailto_field field, const char *value) {
    struct xdg_strv *values = NULL;

    if (mailto == NULL || value == NULL) {
        return -EINVAL;
    }

    values = field_strv(mailto, field);
    if (values == NULL) {
        return -EINVAL;
    }

    return xdg_strv_push(values, value);
}

static int set_string(char **dest, const char *value) {
    char *copy = NULL;

    copy = strdup(value);
    if (copy == NULL) {
        return -ENOMEM;
    }

    free(*dest);
    *dest = copy;

    return 0;
}

int xdg_mailto_set_subject(struct XdgMailto *mailto, const char *subject) {
    if (mailto == NULL || subject == NULL) {
        return -EINVAL;
    }

    return set_string(&mailto->subject, subject);
}

int xdg_mailto_set_body(struct XdgMailto *mailto, const char *body) {
    if (mailto == NULL || body == NULL) {
        return -EINVAL;
    }

    return set_string(&mailto->body, body);
}

static int add_decoded(struct xdg_strv *values, const char *s, size_t len) {
    char *decoded = NULL;
    int r = 0;

    r = xdg_percent_decode(s, len, &decoded);
    if (r < 0) {
        goto out;
    }

    r = xdg_strv_push(values, decoded);

out:
    free(decoded);

    return r;
}

static size_t count_tokens(const char *s, size_t len) {
    size_t count = 0;
    size_t start = 0;

    for (size_t i = 0; i <= len; ++i) {
        if (i == len || s[i] == ',') {
            if (i > start) {
                count++;
            }

            start = i + 1;
        }
    }

    return count;
}

static int parse_address_list(struct xdg_strv *values, const char *s, size_t len) {
    size_t count = 0;
    size_t start = 0;
    int r = 0;

    count = count_tokens(s, len);
    r = xdg_strv_reserve(values, values->len + count);
    if (r < 0) {
        return r;
    }

    for (size_t i = 0; i <= len; ++i) {
        if (i == len || s[i] == ',') {
            if (i > start) {
                r = add_decoded(values, s + start, i - start);

                if (r < 0) {
                    return r;
                }
            }

            start = i + 1;
        }
    }

    return 0;
}

static int set_decoded_string(
        struct XdgMailto *mailto, int (*setter)(struct XdgMailto *, const char *), const char *s, size_t len) {
    char *decoded = NULL;
    int r = 0;

    r = xdg_percent_decode(s, len, &decoded);
    if (r < 0) {
        goto out;
    }

    r = setter(mailto, decoded);

out:
    free(decoded);

    return r;
}

static int apply_query(struct XdgMailto *mailto, const char *key, const char *value, size_t value_len) {
    if (strcasecmp(key, "to") == 0) {
        return parse_address_list(&mailto->to, value, value_len);
    }

    if (strcasecmp(key, "cc") == 0) {
        return parse_address_list(&mailto->cc, value, value_len);
    }

    if (strcasecmp(key, "bcc") == 0) {
        return parse_address_list(&mailto->bcc, value, value_len);
    }

    if (strcasecmp(key, "attach") == 0 || strcasecmp(key, "attachment") == 0) {
        return add_decoded(&mailto->attach, value, value_len);
    }

    if (strcasecmp(key, "subject") == 0) {
        return set_decoded_string(mailto, xdg_mailto_set_subject, value, value_len);
    }

    if (strcasecmp(key, "body") == 0) {
        return set_decoded_string(mailto, xdg_mailto_set_body, value, value_len);
    }

    return 0;
}

int xdg_mailto_parse(struct XdgMailto *mailto, const char *uri) {
    const char *path = NULL;
    const char *end = NULL;
    const char *query = NULL;
    const char *item = NULL;
    size_t path_len = 0;
    int r = 0;

    if (mailto == NULL || uri == NULL) {
        return -EINVAL;
    }

    if (strncasecmp(uri, "mailto:", 7) != 0) {
        return -EINVAL;
    }

    path = uri + 7;

    // RFC 6068: fragment identifiers are meaningless and SHOULD be ignored.
    end = strchr(path, '#');
    if (end == NULL) {
        end = path + strlen(path);
    }

    query = memchr(path, '?', (size_t) (end - path));
    path_len = query != NULL ? (size_t) (query - path) : (size_t) (end - path);

    r = parse_address_list(&mailto->to, path, path_len);
    if (r < 0 || query == NULL) {
        return r;
    }

    item = query + 1;
    while (item < end) {
        const char *amp = memchr(item, '&', (size_t) (end - item));
        const char *item_end = amp != NULL ? amp : end;
        size_t item_len = (size_t) (item_end - item);

        if (item_len > 0) {
            const char *eq = memchr(item, '=', item_len);
            size_t key_len = eq != NULL ? (size_t) (eq - item) : item_len;
            const char *value = eq != NULL ? eq + 1 : item_end;
            size_t value_len = eq != NULL ? item_len - key_len - 1 : 0;
            char *key = NULL;

            r = xdg_percent_decode(item, key_len, &key);
            if (r < 0) {
                return r;
            }

            r = apply_query(mailto, key, value, value_len);
            free(key);
            if (r < 0) {
                return r;
            }
        }

        if (amp == NULL) {
            break;
        }

        item = amp + 1;
    }

    return 0;
}
