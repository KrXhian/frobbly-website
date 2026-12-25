// Copyright 2026 Frobbly Foundation
// SPDX-License-Identifier: Apache-2.0

/* Tables, typed as | rows | of | cells |. */

#include "tables.h"
#include "body.h"
#include "words.h"

enum { MAX_CELLS = 64 };

/* Splits "| a | b |" into cells. Returns how many, or 0 if it isn't a row. */
static int table_row(Str t, Str cells[MAX_CELLS])
{
    size_t i, from = 0;
    int n = 0, bars = 0;
    if (t.len && t.s[0] == '|') { from = 1; bars = 1; }
    for (i = from; i <= t.len; i++) {
        if (i < t.len && t.s[i] == '\\') { i++; continue; }
        if (i < t.len && t.s[i] == '`') {
            size_t close = find(t, i + 1, '`');
            if (close < t.len) i = close;
            continue;
        }
        if (i + 1 < t.len && t.s[i] == '[' && t.s[i + 1] == '[') {
            size_t close = i + 2;
            while (close + 1 < t.len && !(t.s[close] == ']' && t.s[close + 1] == ']')) close++;
            if (close + 1 < t.len) i = close + 1;
            continue;
        }
        if (i < t.len && t.s[i] != '|') continue;
        if (i < t.len) bars++;
        else if (from >= t.len) break; /* the row ended with its bar */
        if (n < MAX_CELLS) cells[n++] = trim(part(t, from, i < t.len ? i : t.len));
        from = i + 1;
    }
    return bars ? n : 0;
}

/* A bar inside a cell is typed \|. */
static Str without_bars(Str t)
{
    Buf b = {0};
    size_t i;
    add(&b, "", 0);
    for (i = 0; i < t.len; i++)
        if (t.s[i] != '\\' || i + 1 >= t.len || t.s[i + 1] != '|') add(&b, t.s + i, 1);
    return str(b.s);
}

/* Reads the line of dashes under the first row. Returns how many columns, or 0. */
static int columns_of(const Str *line, size_t left, Str marks[MAX_CELLS])
{
    Str cells[MAX_CELLS];
    int i, n = left > 1 ? table_row(trim(line[0]), cells) : 0;
    if (!n || table_row(trim(line[1]), marks) != n) return 0;
    for (i = 0; i < n; i++) {
        size_t from = marks[i].len && marks[i].s[0] == ':', dashes;
        dashes = run_of(part(marks[i], from, marks[i].len), '-');
        if (!dashes || from + dashes + (marks[i].s[marks[i].len - 1] == ':') != marks[i].len) return 0;
    }
    return n;
}

size_t table_rows(const Str *line, size_t left)
{
    Str cells[MAX_CELLS];
    size_t rows = 2;
    if (!columns_of(line, left, cells)) return 0;
    while (rows < left && table_row(trim(line[rows]), cells)) rows++;
    return rows;
}

void add_table(Buf *b, const Str *line, size_t rows)
{
    Str marks[MAX_CELLS];
    size_t r;
    int c, columns = columns_of(line, rows, marks);
    adds(b, PAD "<div class=\"wide\" tabindex=\"0\"><table>\n");
    for (r = 0; r < rows; r++) {
        Str cells[MAX_CELLS];
        const char *tag = r ? "td" : "th";
        int n;
        if (r == 1) continue; /* the | --- | line */
        n = table_row(trim(line[r]), cells);
        adds(b, r ? PAD "  <tr>" : PAD "  <thead><tr>");
        for (c = 0; c < columns; c++) {
            int right = marks[c].s[marks[c].len - 1] == ':', middle = right && marks[c].s[0] == ':';
            addall(b, "<", tag, middle ? " class=\"middle\">" : right ? " class=\"right\">" : ">", (char *)NULL);
            if (c < n) add_inline(b, without_bars(cells[c]));
            addall(b, "</", tag, ">", (char *)NULL);
        }
        adds(b, r ? "</tr>\n" : "</tr></thead>\n");
    }
    adds(b, PAD "</table></div>\n");
}
