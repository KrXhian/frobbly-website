// Copyright 2026 Frobbly Foundation
// SPDX-License-Identifier: Apache-2.0

/* Short plain words, for previews and for sharing. */

#include "summary.h"
#include "config.h"
#include <string.h>

char *plain(Str html, size_t max)
{
    Buf b = {0};
    size_t space = 0; /* where the last whole word ended */
    add(&b, "", 0);
    while (html.len) {
        size_t n = 1;
        if (html.s[0] == '<') {
            /* links inside the site are written four times; one is enough */
            if (starts(html, "<a class=\"k") && !starts(html, "<a class=\"k0\""))
                while (html.len && !starts(html, "</a>")) html = part(html, 1, html.len);
            n = find(html, 0, '>') + 1;
            if (!starts(html, "<br>")) { html = part(html, n < html.len ? n : html.len, html.len); continue; }
        }
        if (html.s[0] == '<' || is_space(html.s[0])) {
            if (b.len && b.s[b.len - 1] != ' ') { space = b.len; adds(&b, " "); }
        } else {
            if (html.s[0] == '&') n = find(html, 0, ';') + 1; /* &amp; is one letter */
            else while (n < html.len && ((unsigned char)html.s[n] & 0xC0) == 0x80) n++; /* so is an accented one */
            if (b.len + n > max) {
                if (space) b.len = space;
                while (b.len && strchr(" ,;:-", b.s[b.len - 1])) b.len--;
                adds(&b, "\xE2\x80\xA6"); /* three dots */
                return b.s;
            }
            add(&b, html.s, n);
        }
        html = part(html, n < html.len ? n : html.len, html.len);
    }
    if (b.len && b.s[b.len - 1] == ' ') b.s[--b.len] = '\0';
    return b.s;
}

char *summary_of(const char *body)
{
    const char *end;
    while ((body = strstr(body, "<p>")) != NULL && (end = strstr(body, "</p>")) != NULL) {
        char *words = plain(part(str(body), 0, (size_t)(end - body)), SUMMARY);
        if (*words) return words;
        body = end;
    }
    return plain(str(""), 0);
}
