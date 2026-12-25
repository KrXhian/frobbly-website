// Copyright 2026 Frobbly Foundation
// SPDX-License-Identifier: Apache-2.0

/* Links: to other posts, to other pages and to other websites. */

#include "links.h"
#include "files.h"
#include "pictures.h"
#include "words.h"
#include <string.h>

int in_link;

/* The night and animation buttons are remembered in the address, so each link
   inside the site is written once per choice. style.css shows the right one. */
static const char *const choices[4][2] = {{"k0", ""}, {"km", "~m"}, {"kn", "~n"}, {"kmn", "~mn"}};

void add_link(Buf *b, const char *href, const char *words)
{
    int i;
    for (i = 0; i < 4; i++)
        addall(b, "<a class=\"", choices[i][0], "\" href=\"", href, i ? "#" : "", choices[i][1],
               "\">", words, "</a>", (char *)NULL);
}

void add_post_link(Buf *b, const char *folder, const Post *p, const char *words)
{
    Buf href = {0};
    addall(&href, folder, p->slug, ".html", (char *)NULL);
    add_link(b, href.s, words);
}

size_t scheme(Str url)
{
    size_t i;
    if (!url.len || !is_alnum(url.s[0]) || is_digit(url.s[0])) return 0;
    for (i = 1; i < url.len; i++) {
        char c = url.s[i];
        if (c == ':') return i + 1;
        if (!is_alnum(c) && c != '+' && c != '.' && c != '-') return 0;
    }
    return 0;
}

int is_web(Str url) { return starts(url, "http://") || starts(url, "https://"); }

/* The address in "(address)", which starts at i. Returns where it ends, or 0. */
static size_t link_target(Str t, size_t i, Str *url)
{
    size_t from = i + 1, end = from;
    int depth = 1;
    if (i >= t.len || t.s[i] != '(') return 0;
    if (from < t.len && t.s[from] == '<') { /* (<an address with spaces>) */
        end = find(t, from, '>');
        *url = trim(part(t, from + 1, end));
        return url->len && end + 1 < t.len && t.s[end + 1] == ')' ? end + 2 : 0;
    }
    for (; end < t.len; end++) {
        if (t.s[end] == '(') depth++;
        else if (t.s[end] == ')' && --depth == 0) break;
    }
    if (end >= t.len) return 0;
    *url = trim(part(t, from, end));
    if (url->len > 1 && url->s[url->len - 1] == '"') { /* (address "a title") */
        size_t quote = find(*url, 0, '"');
        if (quote && is_space(url->s[quote - 1])) *url = trim(part(*url, 0, quote));
    }
    return url->len ? end + 1 : 0;
}

size_t add_note_link(Buf *b, Str t, int picture)
{
    size_t end = 2, bar;
    Str target, label;
    const Post *p;
    Buf words = {0};

    if (t.len < 5 || t.s[0] != '[' || t.s[1] != '[') return 0;
    while (end + 1 < t.len && !(t.s[end] == ']' && t.s[end + 1] == ']')) end++;
    if (end + 1 >= t.len) return 0;
    t = part(t, 2, end);
    bar = find(t, 0, '|');
    target = trim(part(t, 0, bar));
    label = bar < t.len ? trim(part(t, bar + 1, t.len)) : part(t, 0, 0);
    if (!target.len) return 0;
    if (picture) {
        add_picture(b, target, label);
        return end + 2;
    }
    add(&words, "", 0);
    add_safe(&words, label.len ? label : note_name(target).len ? note_name(target) : target);
    p = in_link ? NULL : find_post(target);
    if (p) add_post_link(b, "", p, label.len ? words.s : p->title);
    else adds(b, words.s);
    if (!p && !in_link)
        warning(current, "No published post is called '%.*s', so that link is plain words.", (int)target.len, target.s);
    return end + 2;
}

size_t add_words_link(Buf *b, Str t, int picture)
{
    size_t mid, end;
    int depth = 0;
    Str url, label;
    Buf words = {0};

    for (mid = 0; mid < t.len; mid++) {
        if (t.s[mid] == '[') depth++;
        else if (t.s[mid] == ']' && --depth == 0) break;
    }
    if (mid >= t.len || !(end = link_target(t, mid + 1, &url))) return 0;
    label = part(t, 1, mid);
    if (scheme(url) && !is_web(url) && (picture || !starts(url, "mailto:"))) { /* javascript: and the like */
        add_safe(b, part(t, 0, end));
        return end;
    }
    if (picture) {
        add_picture(b, url, label);
        return end;
    }
    add(&words, "", 0);
    if (in_link) {
        add_inline(&words, label);
        adds(b, words.s);
        return end;
    }
    in_link = 1;
    add_inline(&words, label.len ? label : url);
    in_link = 0;
    if (scheme(url)) {
        adds(b, "<a href=\"");
        add_safe(b, url);
        addall(b, "\">", words.s, "</a>", (char *)NULL);
    } else {
        const Post *p = find_post(url);
        if (p) add_post_link(b, "", p, words.s);
        else {
            adds(b, words.s);
            warning(current, "No published post is called '%.*s', so that link is plain words. "
                 "Links to other pages need the full https:// address.", (int)url.len, url.s);
        }
    }
    return end;
}

size_t add_address(Buf *b, Str t)
{
    size_t from = is_web(t) ? find(t, 0, '/') + 2 : 0, end = from;
    if (!from) return 0;
    while (end < t.len && !is_space(t.s[end]) && !strchr("<>\"|", t.s[end])) end++;
    /* a full stop at the end belongs to the sentence, and so does a lone bracket */
    while (end > from && strchr(".,;:!?)*=~", t.s[end - 1])) {
        if (t.s[end - 1] == ')' && count(part(t, 0, end), '(') >= count(part(t, 0, end), ')')) break;
        end--;
    }
    if (end == from) return 0;
    t = part(t, 0, end);
    if (!in_link) { adds(b, "<a href=\""); add_safe(b, t); adds(b, "\">"); }
    add_safe(b, t);
    if (!in_link) adds(b, "</a>");
    return end;
}
