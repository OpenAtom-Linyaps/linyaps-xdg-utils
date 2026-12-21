// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: LGPL-3.0-or-later

#ifndef LINYAPS_XDG_UTILS_COMMON_LOG
#define LINYAPS_XDG_UTILS_COMMON_LOG

void xdg_log_error(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

void xdg_log_errno(int error, const char *fmt, ...) __attribute__((format(printf, 2, 3)));

#endif
