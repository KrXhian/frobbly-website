// Copyright 2026 Frobbly Foundation
// SPDX-License-Identifier: Apache-2.0

/* A whole note, turned into HTML block by block. */

#include "body.h"
#include "files.h"
#include "flow.h"
#include "languages.h"
#include "lines.h"
#include "tables.h"
#include "words.h"
#include <stdio.h>
#include <string.h>

enum { MAX_LISTS = 32 };

typedef struct {
    Buf out;
    int in_paragraph, lists;
    struct { size_t indent; char kind; long number; } list[MAX_LISTS]; /* the open lists, outermost first */
} Body;

static void end_paragraph(Body *y)
{
    if (y->in_paragraph) adds(&y->out, "</p>\n");
    y->in_paragraph = 0;
}

static void close_list(Body *y)
{
    adds(&y->out, y->list[--y->lists].kind == 'o' ? "</li>\n" PAD "</ol>\n" : "</li>\n" PAD "</ul>\n");
}

/* Ends the paragraph, and the lists that a block with this indent isn't part of. */
static void start_block(Body *y, size_t indent)
{
    end_paragraph(y);
    while (y->lists && (indent < 2 || indent <= y->list[y->lists - 1].indent)) close_list(y);
    if (y->lists) adds(&y->out, "\n");
}

static void add_item(Body *y, size_t indent, char kind, long number, Str words)
{
    int same;
    long expected;
    end_paragraph(y);
    while (y->lists && indent < y->list[y->lists - 1].indent) close_list(y);
    if (y->lists && indent == y->list[y->lists - 1].indent && kind != y->list[y->lists - 1].kind) close_list(y);
    same = y->lists && (indent == y->list[y->lists - 1].indent || y->lists == MAX_LISTS);
    if (same) adds(&y->out, "</li>\n");
    else {
        adds(&y->out, y->lists ? "\n" : "");
        adds(&y->out, kind == 'o' ? PAD "<ol>\n" : PAD "<ul class=\"pads\">\n");
        y->list[y->lists].indent = indent;
        y->list[y->lists].kind = kind;
        y->list[y->lists++].number = 0;
    }

    expected = y->list[y->lists - 1].number + 1;
    y->list[y->lists - 1].number = number;
    if (kind == 'o' && number != expected) {
        char value[48];
        sprintf(value, PAD "  <li value=\"%ld\">", number);
        adds(&y->out, value);
    } else if (words.len > 2 && kind == 'u' && words.s[0] == '[' && words.s[2] == ']'
               && strchr(" xX", words.s[1]) && (words.len == 3 || is_space(words.s[3]))) {
        adds(&y->out, words.s[1] == ' ' ? PAD "  <li class=\"todo\"><input type=\"checkbox\" disabled aria-label=\"To do\"> "
                                        : PAD "  <li class=\"todo\"><input type=\"checkbox\" checked disabled aria-label=\"Done\"> ");
        words = trim(part(words, 3, words.len));
    } else adds(&y->out, PAD "  <li>");
    add_inline(&y->out, words);
}

/* Lines shown exactly as typed. */
static void add_box(Body *y, const Str *line, size_t from, size_t to, size_t indent)
{
    size_t i, first = from;
    adds(&y->out, PAD "<pre tabindex=\"0\"><code>");
    for (; from < to; from++) {
        Str t = line[from];
        for (i = 0; i < indent && t.len && (t.s[0] == ' ' || t.s[0] == '\t'); i++) t = part(t, 1, t.len);
        if (from > first) adds(&y->out, "\n");
        add_safe(&y->out, t);
    }
    adds(&y->out, "</code></pre>\n");
}

/* Each take_ function below looks at line i. When a block of its kind starts
   there, it writes the block and returns the line after it. Otherwise 0. */

/* ``` a box of code ```, the languages bar, or a flow */
static size_t take_code(Body *y, const Str *line, size_t lines, size_t i)
{
    size_t end, indent = indent_of(line[i]);
    Str t = trim(line[i]), name;
    size_t n = t.len ? run_of(t, t.s[0]) : 0;
    if (n < 3 || !(t.s[0] == '~' || (t.s[0] == '`' && find(t, n, '`') == t.len))) return 0;
    name = trim(part(t, n, t.len));
    for (end = i + 1; end < lines; end++) {
        Str close = trim(line[end]);
        if (run_of(close, t.s[0]) >= n && run_of(close, t.s[0]) == close.len) break;
    }
    start_block(y, indent);
    if (name.len == 9 && starts(name, "languages")) add_languages(&y->out, end > i + 1 ? trim(line[i + 1]) : part(t, 0, 0));
    else if (!starts(name, "mermaid") || !add_flow(&y->out, line, i + 1, end)) {
        if (starts(name, "mermaid"))
            warning(current, "Without JavaScript, only steps like A[Write] --> B[Push] can be drawn, so this diagram shows as text.");
        add_box(y, line, i + 1, end, indent);
    }
    return end + 1;
}

/* <!-- notes to self, and Skillweaver's own layout notes --> */
static size_t take_comment(Body *y, const Str *line, size_t lines, size_t i)
{
    if (!starts(trim(line[i]), "<!--")) return 0;
    for (; i < lines; i++) {
        Str s = line[i];
        while (s.len > 2 && memcmp(s.s, "-->", 3) != 0) s = part(s, 1, s.len);
        if (s.len > 2) {
            end_paragraph(y);
            return i + 1;
        }
    }
    return 0;
}

/* $$ math $$ */
static size_t take_math(Body *y, const Str *line, size_t lines, size_t i)
{
    size_t end = i, from = 0, to, indent = indent_of(line[i]);
    Str t = trim(line[i]), rest, *copy;
    if (!starts(t, "$$")) return 0;
    rest = trim(part(t, 2, t.len));
    while (!(rest.len > 1 && memcmp(rest.s + rest.len - 2, "$$", 2) == 0) && ++end < lines)
        rest = trim(line[end]);
    if (end >= lines) return 0;

    to = end - i + 1;
    copy = grab(NULL, to * sizeof *copy);
    memcpy(copy, line + i, to * sizeof *copy);
    copy[0] = trim(part(t, 2, t.len));
    copy[to - 1] = trim(copy[to - 1]);
    copy[to - 1].len -= 2;
    copy[to - 1] = trim(copy[to - 1]);
    if (!copy[0].len) from = 1;
    if (to > from && !copy[to - 1].len) to--;
    warning(current, "Formulas need JavaScript, so this one shows as typed.");
    start_block(y, indent);
    add_box(y, copy, from, to, indent);
    return end + 1;
}

/* | a | table | */
static size_t take_table(Body *y, const Str *line, size_t lines, size_t i)
{
    Str words;
    size_t rows = heading(without_name(trim(line[i])), &words) ? 0 : table_rows(line + i, lines - i);
    if (!rows) return 0;
    start_block(y, indent_of(line[i]));
    add_table(&y->out, line + i, rows);
    return i + rows;
}

/* > a quote, which can hold any other block */
static size_t take_quote(Body *y, const Str *line, size_t lines, size_t i)
{
    size_t indent = indent_of(line[i]);
    Buf inside = {0};
    Str t = trim(line[i]);
    if (!t.len || t.s[0] != '>') return 0;
    for (; i < lines && (t = trim(line[i])).len && t.s[0] == '>'; i++) {
        t = without_name(part(t, t.len > 1 && t.s[1] == ' ' ? 2 : 1, t.len));
        add(&inside, t.s, t.len);
        adds(&inside, "\n");
    }
    start_block(y, indent);
    addall(&y->out, PAD "<blockquote>\n", body_html(inside.s), PAD "</blockquote>\n", (char *)NULL);
    return i;
}

/* Everything that fits on one line: a heading, a divider, a list item or words. */
static void add_line(Body *y, Str line)
{
    static const char *const tags[] = {"", "h2", "h2", "h3", "h4", "h5", "h5"}; /* h1 is the post's title */
    size_t indent = indent_of(line), n;
    Str t = without_name(trim(line)), words;
    long number = 0;
    char kind;

    if (!t.len) end_paragraph(y);
    else if ((n = heading(t, &words)) != 0) {
        start_block(y, 0);
        if (words.len) {
            addall(&y->out, PAD "<", tags[n], ">", (char *)NULL);
            add_inline(&y->out, words);
            addall(&y->out, "</", tags[n], ">\n", (char *)NULL);
        }
    } else if (is_divider(t)) {
        start_block(y, 0);
        adds(&y->out, PAD "<hr>\n");
    } else if ((kind = list_item(t, &words, &number)) != 0) {
        if (words.len) add_item(y, indent, kind, number, words); /* else a bullet left empty */
    } else {
        if (y->in_paragraph) adds(&y->out, "<br>\n" PAD "   ");
        else {
            start_block(y, indent);
            adds(&y->out, PAD "<p>");
        }
        y->in_paragraph = 1;
        add_inline(&y->out, t);
    }
}

char *body_html(const char *text)
{
    static size_t (*const take[])(Body *, const Str *, size_t, size_t) =
        {take_code, take_comment, take_math, take_table, take_quote};
    enum { KINDS = sizeof take / sizeof *take };
    Body y = {{0}};
    Str *line = NULL, one;
    size_t lines = 0, room = 0, i = 0;

    while (next_line(&text, &one)) {
        if (lines == room) line = grab(line, (room = room * 2 + 64) * sizeof *line);
        line[lines++] = one;
    }
    add(&y.out, "", 0);

    while (i < lines) {
        size_t k, next = 0;
        for (k = 0; k < KINDS && !next; k++) next = take[k](&y, line, lines, i);
        if (!next) add_line(&y, line[i]);
        i = next ? next : i + 1;
    }
    start_block(&y, 0);
    return y.out.s;
}
