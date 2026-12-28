// Copyright 2026 Frobbly Foundation
// SPDX-License-Identifier: Apache-2.0

/* Pictures: finding the file, and the big view that opens on a click. */

#include "pictures.h"
#include "body.h"
#include "config.h"
#include "files.h"
#include "links.h"
#include <stdio.h>
#include <string.h>

/* my%20cat.png becomes my cat.png */
static Str decoded(Str t)
{
    static const char hex[] = "0123456789abcdef";
    Buf b = {0};
    size_t i;
    add(&b, "", 0);
    for (i = 0; i < t.len; i++) {
        const char *hi = i + 2 < t.len && t.s[i] == '%' ? strchr(hex, lower(t.s[i + 1])) : NULL;
        const char *lo = hi ? strchr(hex, lower(t.s[i + 2])) : NULL;
        char c = lo ? (char)((hi - hex) * 16 + (lo - hex)) : t.s[i];
        if (c) add(&b, &c, 1);
        if (lo) i += 2;
    }
    return str(b.s);
}

/* Finds a picture the way Skillweaver does: next to the post first, then by its
   name in the _assets folder. Returns its address as seen from inside blogs/. */
static char *picture_url(Str src)
{
    static const char *const places[] = {POSTS "_assets/images/", BLOG "_assets/images/", "_assets/images/"};
    const char *p, *name;
    Buf path = {0}, url = {0};
    size_t i;
    int tries;

    for (tries = 0; tries < 2; tries++, src = decoded(src)) {
        path.len = 0;
        if (src.len && src.s[0] == '/') add(&path, src.s + 1, src.len - 1);
        else { adds(&path, POSTS); add(&path, src.s, src.len); }
        if (is_file(path.s)) break;
        name = base_name(path.s);
        name = memcpy(grab(NULL, strlen(name) + 1), name, strlen(name) + 1);
        for (i = 0; i < 3; i++) {
            path.len = 0;
            addall(&path, places[i], name, (char *)NULL);
            if (*name && is_file(path.s)) break;
        }
        if (i < 3) break;
    }
    if (tries == 2) fail(current, "Can't find the picture '%s'. Capital letters count.", src.s);

    if (strncmp(path.s, BLOG, strlen(BLOG)) == 0) p = path.s + strlen(BLOG);
    else { adds(&url, "../"); p = path.s; }
    for (; *p; p++) {
        char code[4];
        if (is_alnum(*p) || strchr("/._-~", *p)) { add(&url, p, 1); continue; }
        sprintf(code, "%%%02X", (unsigned)(unsigned char)*p);
        adds(&url, code);
    }
    return url.s;
}

static void add_img(Buf *b, const char *address, Str alt)
{
    addall(b, "<img src=\"", address, "\" alt=\"", (char *)NULL);
    add_safe(b, alt);
    adds(b, "\">");
}

/* The zoom is a row of hidden radio buttons, one per size, and labels that pick the next
   or the last one. style.css (.big) shows only the labels that fit the size picked now. */
static void add_big(Buf *b, const char *address, Str alt)
{
    enum { SIZES = 4 };
    static const char *const size[] = {"Whole picture", "1.5 times bigger", "2 times bigger", "3 times bigger"};
    static int pictures;
    char id[32], now[4], less[4], more[4];
    Buf tools = {0}, spots = {0};
    int i;

    /* In browsers where the wheel zooms, this grid tells where the mouse is. */
    adds(&spots, "<span class=\"spots\">");
    for (i = 0; i < 9; i++) adds(&spots, "<span><i></i><i></i><i></i><i></i><i></i><i></i><i></i><i></i>"
                                         "<i></i><i></i><i></i><i></i><i></i><i></i><i></i><i></i></span>");
    adds(&spots, "</span>");

    sprintf(id, "picture-%d", ++pictures);
    addall(b, "<span class=\"picture\"><button type=\"button\" popovertarget=\"", id, "\" aria-label=\"Enlarge: ", (char *)NULL);
    add_safe(b, alt.len ? alt : str("picture"));
    adds(b, "\">");
    add_img(b, address, alt);
    addall(b, "</button><a href=\"", address, "\" aria-label=\"Open the picture\"></a>\n"
           PAD "  <span class=\"big\" id=\"", id, "\" popover role=\"dialog\" aria-label=\"", (char *)NULL);
    add_safe(b, alt.len ? alt : str("Picture"));
    adds(b, "\">\n");
    for (i = 1; i <= SIZES; i++) {
        sprintf(now, "%d", i);
        addall(b, PAD "    <input type=\"radio\" class=\"size", now, "\" id=\"", id, "-", now, "\" name=\"", id,
               "\" aria-label=\"", size[i - 1], "\" autocomplete=\"off\"", i == 1 ? " checked" : "", ">\n", (char *)NULL);
    }
    addall(b, PAD "    <span class=\"view\"><button type=\"button\" class=\"away\" popovertarget=\"", id,
           "\" popovertargetaction=\"hide\" tabindex=\"-1\" aria-label=\"Close\"></button><span class=\"zoomer\">", (char *)NULL);
    add_img(b, address, alt);
    for (i = 1; i <= SIZES; i++) {
        sprintf(now, "%d", i);
        sprintf(less, "%d", i > 1 ? i - 1 : i);
        sprintf(more, "%d", i < SIZES ? i + 1 : i);
        /* A click on the picture itself zooms in, and at the biggest size it goes back to the start. */
        addall(b, "<label class=\"at", now, "\" for=\"", id, "-", i < SIZES ? more : "1", "\"></label>", (char *)NULL);
        addall(&tools, "<label class=\"less at", now, "\" for=\"", id, "-", less, "\"></label>"
               "<label class=\"more at", now, "\" for=\"", id, "-", more, "\"></label>", (char *)NULL);
    }
    addall(b, spots.s, "</span>", spots.s, "</span>\n" PAD "    <span class=\"tools\">", tools.s, "</span>\n"
           PAD "    <button type=\"button\" class=\"close\" popovertarget=\"", id,
           "\" popovertargetaction=\"hide\" aria-label=\"Close\"></button>\n" PAD "  </span></span>", (char *)NULL);
}

void add_picture(Buf *b, Str src, Str alt, int zoom)
{
    Buf address = {0};
    if (is_web(src)) add_safe(&address, src);
    else adds(&address, picture_url(src));
    if (zoom) add_big(b, address.s, alt);
    else add_img(b, address.s, alt);
}
