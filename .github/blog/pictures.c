// Copyright 2026 Frobbly Foundation
// SPDX-License-Identifier: Apache-2.0

/* Pictures: finding the file and writing its address. */

#include "pictures.h"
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

void add_picture(Buf *b, Str src, Str alt)
{
    adds(b, "<img src=\"");
    if (is_web(src)) add_safe(b, src);
    else adds(b, picture_url(src));
    adds(b, "\" alt=\"");
    add_safe(b, alt);
    adds(b, "\">");
}
