// Copyright 2026 Frobbly Foundation
// SPDX-License-Identifier: Apache-2.0

/* The words inside a line: bold, italic, code, links and so on. */

#include "words.h"
#include "links.h"
#include <string.h>

/* Each add_ function below writes what it finds at the start of t and returns
   how much of t that used up, or 0 when t starts with something else. */

static size_t add_code(Buf *b, Str t)
{
    size_t ticks = 0, i, run;
    while (ticks < t.len && t.s[ticks] == '`') ticks++;
    for (i = ticks; i < t.len; i += run ? run : 1) {
        for (run = 0; i + run < t.len && t.s[i + run] == '`'; run++) {}
        if (run == ticks) {
            Str code = part(t, ticks, i);
            if (ticks > 1) code = trim(code);
            adds(b, "<code>");
            add_safe(b, code);
            adds(b, "</code>");
            return i + run;
        }
    }
    add(b, t.s, ticks);
    return ticks;
}

/* **bold**, *italic*, ~~crossed out~~ and ==highlighted== */
static size_t add_marked(Buf *b, Str t, const char *mark, const char *tag)
{
    size_t n = strlen(mark), end;
    if (t.len <= 2 * n || memcmp(t.s, mark, n) != 0 || is_space(t.s[n])) return 0;
    if (n == 1 && t.s[1] == mark[0]) return 0;
    for (end = n + 1; end + n <= t.len; end++) {
        if (t.s[end] == '`') { /* marks inside `code` don't count */
            size_t close = find(t, end + 1, '`');
            if (close < t.len) end = close;
            continue;
        }
        if (memcmp(t.s + end, mark, n) != 0) continue;
        if (n == 1 && end + 1 < t.len && t.s[end + 1] == mark[0]) { end++; continue; } /* ** inside * */
        if (is_space(t.s[end - 1])) continue;
        while (end + n < t.len && t.s[end + n] == mark[0]) end++; /* ***both*** */
        addall(b, "<", tag, ">", (char *)NULL);
        add_inline(b, part(t, n, end));
        addall(b, "</", tag, ">", (char *)NULL);
        return end + n;
    }
    return 0;
}

/* Skillweaver keeps text colors and line breaks in cells as small HTML tags.
   Breaks stay. The site has its own colors, so those tags are dropped. */
static size_t add_tag(Buf *b, Str t)
{
    size_t end = find(t, 0, '>') + 1;
    if (end > t.len) return 0;
    if (starts(t, "<br>") || starts(t, "<br/>") || starts(t, "<br />")) adds(b, "<br>");
    else if (!starts(t, "</span>") && !starts(t, "<span data-color=") && !starts(t, "<span data-bg=")) return 0;
    return end;
}

void add_inline(Buf *b, Str t)
{
    while (t.len) {
        size_t used = 0;
        Str rest = part(t, 1, t.len);
        switch (t.s[0]) {
        case '`': used = add_code(b, t); break;
        case '!':
            if (rest.len && rest.s[0] == '[') {
                used = add_note_link(b, rest, 1);
                if (!used) used = add_words_link(b, rest, 1);
                if (used) used++;
            }
            break;
        case '[':
            used = add_note_link(b, t, 0);
            if (!used) used = add_words_link(b, t, 0);
            break;
        case '*':
            used = add_marked(b, t, "**", "strong");
            if (!used) used = add_marked(b, t, "*", "em");
            break;
        case '~': used = add_marked(b, t, "~~", "del"); break;
        case '=': used = add_marked(b, t, "==", "mark"); break;
        case '<': used = add_tag(b, t); break;
        case 'h': used = add_address(b, t); break;
        case '\\':
            if (rest.len && strchr("`*[]~=$", rest.s[0])) { add_safe(b, part(rest, 0, 1)); used = 2; }
            break;
        }
        if (!used) { add_safe(b, part(t, 0, 1)); used = 1; }
        t = part(t, used, t.len);
    }
}

void add_title(Buf *b, Str t)
{
    in_link = 1;
    add_inline(b, t);
    in_link = 0;
}
