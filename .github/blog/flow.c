// Copyright 2026 Frobbly Foundation
// SPDX-License-Identifier: Apache-2.0

/* Simple Mermaid flows, drawn as a list. style.css (.flow) adds the boxes and arrows. */

#include "flow.h"
#include "body.h"
#include <string.h>

enum { MAX_STEPS = 32 };

typedef struct { Str name, words; } Step;

/* Takes a step like A or A[Write a note] off the front of *t. */
static int take_step(Str *t, Step *step)
{
    size_t n = 0;
    while (n < t->len && (is_alnum(t->s[n]) || t->s[n] == '_')) n++;
    if (!n) return 0;
    step->name = step->words = part(*t, 0, n);
    *t = part(*t, n, t->len);
    if (t->len && t->s[0] == '[') {
        size_t end = find(*t, 0, ']');
        if (end == t->len) return 0;
        step->words = trim(part(*t, 1, end));
        *t = part(*t, end + 1, t->len);
        if (step->words.len > 1 && step->words.s[0] == '"' && step->words.s[step->words.len - 1] == '"')
            step->words = part(step->words, 1, step->words.len - 1);
    }
    *t = trim(*t);
    return step->words.len > 0;
}

static int same(Str a, Str b)
{
    return a.len == b.len && memcmp(a.s, b.s, a.len) == 0;
}

int add_flow(Buf *b, const Str *line, size_t from, size_t to)
{
    Step step[MAX_STEPS], next;
    int i, steps = 0;

    while (from < to && !trim(line[from]).len) from++;
    if (from == to || !(starts(trim(line[from]), "flowchart") || starts(trim(line[from]), "graph"))) return 0;

    while (++from < to) {
        Str t = trim(line[from]);
        int first = 1;
        if (!t.len || starts(t, "%%")) continue;
        do {
            if (!first) t = trim(part(t, 3, t.len));
            if (!take_step(&t, &next)) return 0;
            for (i = 0; i < steps && !same(step[i].name, next.name); i++) ;
            /* A line has to go on from the last step, and an arrow has to lead to a new one. */
            if (steps && first ? i != steps - 1 : i < steps) return 0;
            if (i == steps) {
                if (steps == MAX_STEPS) return 0;
                step[steps++] = next;
            }
            first = 0;
        } while (starts(t, "-->"));
        if (t.len) return 0;
    }
    if (steps < 2) return 0;

    adds(b, PAD "<ol class=\"flow\">\n");
    for (i = 0; i < steps; i++) {
        adds(b, PAD "  <li>");
        add_safe(b, step[i].words);
        adds(b, "</li>\n");
    }
    adds(b, PAD "</ol>\n");
    return 1;
}
