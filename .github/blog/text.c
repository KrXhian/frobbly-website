// Copyright 2026 Frobbly Foundation
// SPDX-License-Identifier: Apache-2.0

/* Text that grows (Buf) and pieces of text (Str). */

#include "text.h"
#include "files.h"
#include <stdarg.h>
#include <string.h>

void add(Buf *b, const char *s, size_t n)
{
    if (b->len + n + 1 > b->cap) {
        b->cap = (b->len + n + 1) * 2;
        b->s = grab(b->s, b->cap);
    }
    if (n) memcpy(b->s + b->len, s, n);
    b->len += n;
    b->s[b->len] = '\0';
}

void adds(Buf *b, const char *s) { add(b, s, strlen(s)); }

void addall(Buf *b, ...)
{
    va_list ap;
    const char *s;
    va_start(ap, b);
    while ((s = va_arg(ap, const char *)) != NULL) adds(b, s);
    va_end(ap);
}

void add_safe(Buf *b, Str t)
{
    size_t i;
    for (i = 0; i < t.len; i++) {
        switch (t.s[i]) {
        case '&': adds(b, "&amp;"); break;
        case '<': adds(b, "&lt;"); break;
        case '>': adds(b, "&gt;"); break;
        case '"': adds(b, "&quot;"); break;
        default: add(b, t.s + i, 1);
        }
    }
}

int is_space(char c) { return c == ' ' || (c >= '\t' && c <= '\r'); }

int is_digit(char c) { return c >= '0' && c <= '9'; }

char lower(char c) { return c >= 'A' && c <= 'Z' ? (char)(c + 32) : c; }

int is_alnum(char c) { c = lower(c); return is_digit(c) || (c >= 'a' && c <= 'z'); }

Str str(const char *s)
{
    Str t;
    t.s = s;
    t.len = strlen(s);
    return t;
}

Str part(Str t, size_t from, size_t to)
{
    Str p;
    p.s = t.s + from;
    p.len = to - from;
    return p;
}

Str trim(Str t)
{
    while (t.len && is_space(t.s[0])) { t.s++; t.len--; }
    while (t.len && is_space(t.s[t.len - 1])) t.len--;
    return t;
}

size_t find(Str t, size_t i, char c)
{
    while (i < t.len && t.s[i] != c) i++;
    return i;
}

int starts(Str t, const char *word) /* ignores upper and lower case */
{
    size_t i, n = strlen(word);
    if (t.len < n) return 0;
    for (i = 0; i < n; i++) if (lower(t.s[i]) != word[i]) return 0;
    return 1;
}

size_t count(Str t, char c)
{
    size_t i, n = 0;
    for (i = 0; i < t.len; i++) n += t.s[i] == c;
    return n;
}

size_t run_of(Str t, char c)
{
    size_t n = 0;
    while (n < t.len && t.s[n] == c) n++;
    return n;
}

int next_line(const char **text, Str *line)
{
    const char *p = *text;
    if (!*p) return 0;
    line->s = p;
    line->len = strcspn(p, "\r\n");
    p += line->len;
    if (p[0] == '\r' && p[1] == '\n') p += 2;
    else if (*p) p++;
    *text = p;
    return 1;
}
