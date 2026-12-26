// Copyright 2026 Frobbly Foundation
// SPDX-License-Identifier: Apache-2.0

/* The bar that shows which languages this website is written in. It counts the
 * bytes in the latest commit, the same way GitHub does for its own bar, so it is
 * right again after every push. */

#include "languages.h"
#include "body.h"
#include "files.h"
#include "words.h"
#include <stdio.h>
#include <stdlib.h>

/* The class picks the colour in style.css (.languages). */
typedef struct { const char *name, *class, *ending, *other; long bytes; } Language;

static int ends(Str t, const char *ending)
{
    Str e = str(ending);
    return t.len > e.len && starts(part(t, t.len - e.len, t.len), ending);
}

static int biggest_first(const void *a, const void *b)
{
    const Language *x = a, *y = b;
    return (y->bytes > x->bytes) - (y->bytes < x->bytes);
}

void add_languages(Buf *b, Str words)
{
    Language all[] = {
        {"HTML", "html", ".html", ".html", 0},
        {"CSS", "css", ".css", ".css", 0},
        {"C", "c", ".c", ".h", 0},
    };
    enum { LANGUAGES = sizeof all / sizeof *all };
    const char *files = output_of("git ls-tree -r -l HEAD");
    Buf bar = {0}, names = {0};
    long total = 0;
    Str line;
    int i;

    /* Each line is: mode, type, id, size, a tab, then the file's name */
    while (next_line(&files, &line)) {
        size_t tab = find(line, 0, '\t'), size = tab;
        while (size && is_digit(line.s[size - 1])) size--;
        for (i = 0; i < LANGUAGES; i++) {
            long bytes;
            if (tab == line.len || (!ends(line, all[i].ending) && !ends(line, all[i].other))) continue;
            bytes = atol(line.s + size);
            all[i].bytes += bytes;
            total += bytes;
            break;
        }
    }
    if (!total) {
        warning(current, "Git couldn't list the website's files, so the languages bar is left out.");
        return;
    }

    qsort(all, LANGUAGES, sizeof *all, biggest_first);
    for (i = 0; i < LANGUAGES && all[i].bytes; i++) {
        char share[32];
        sprintf(share, "%.1f", 100.0 * (double)all[i].bytes / (double)total);
        addall(&bar, "<i class=\"", all[i].class, "\" style=\"flex-grow: ", share, "\"></i>", (char *)NULL);
        addall(&names, PAD "    <li><i class=\"", all[i].class, "\"></i><b>", all[i].name, "</b> ", share, "%</li>\n", (char *)NULL);
    }
    adds(b, PAD "<figure class=\"languages\">\n");
    if (words.len) {
        adds(b, PAD "  <figcaption>");
        add_inline(b, words);
        adds(b, "</figcaption>\n");
    }
    addall(b, PAD "  <div aria-hidden=\"true\">", bar.s, "</div>\n"
           PAD "  <ul>\n", names.s, PAD "  </ul>\n" PAD "</figure>\n", (char *)NULL);
}
