// Copyright 2026 Frobbly Foundation
// SPDX-License-Identifier: Apache-2.0

/* Telling what kind of line this is. */

#include "lines.h"
#include <string.h>

size_t indent_of(Str line)
{
    size_t i, n = 0;
    for (i = 0; i < line.len && (line.s[i] == ' ' || line.s[i] == '\t'); i++) n += line.s[i] == '\t' ? 2 : 1;
    return n;
}

Str without_name(Str t)
{
    size_t i = t.len;
    while (i && (is_alnum(t.s[i - 1]) || t.s[i - 1] == '-')) i--;
    if (!i || t.s[i - 1] != '^' || t.len - i < 4 || t.len - i > 16) return t;
    if (i > 1 && !is_space(t.s[i - 2])) return t;
    return trim(part(t, 0, i - 1));
}

size_t heading(Str line, Str *words)
{
    size_t n = run_of(line, '#'), end = line.len;
    if (!n || n > 6 || (n < line.len && !is_space(line.s[n]))) return 0;
    while (end > n && line.s[end - 1] == '#') end--;
    if (is_space(line.s[end - 1]) || end == n) line.len = end; /* ## Heading ## */
    *words = without_name(trim(part(line, n, line.len)));
    return n;
}

int is_divider(Str t)
{
    size_t i, n = 0;
    if (!t.len || !strchr("-*_", t.s[0])) return 0;
    for (i = 0; i < t.len; i++) {
        if (t.s[i] == t.s[0]) n++;
        else if (!is_space(t.s[i])) return 0;
    }
    return n >= 3;
}

char list_item(Str t, Str *words, long *number)
{
    size_t n = 0;
    if (t.len && strchr("-*+", t.s[0])) n = 1;
    else {
        *number = 0;
        while (n < t.len && n < 9 && is_digit(t.s[n])) *number = *number * 10 + (t.s[n++] - '0');
        if (!n || n >= t.len || t.s[n] != '.') return 0;
        n++;
    }
    if (n < t.len && !is_space(t.s[n])) return 0;
    *words = without_name(trim(part(t, n, t.len)));
    return n == 1 ? 'u' : 'o';
}
