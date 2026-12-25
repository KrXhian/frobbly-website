// Copyright 2026 Frobbly Foundation
// SPDX-License-Identifier: Apache-2.0

/* The pages themselves: Home's list, the Blog page and one page per post. */

#include "pages.h"
#include "config.h"
#include "files.h"
#include "links.h"
#include "summary.h"
#include <stdio.h>
#include <string.h>

/* Replaces what sits between <!-- name:start --> and <!-- name:end -->. */
static Buf fill(const char *page, const char *name, const Buf *content, const char *path)
{
    Buf start = {0}, end = {0}, out = {0};
    const char *a, *b;
    addall(&start, "<!-- ", name, ":start -->", (char *)NULL);
    addall(&end, "<!-- ", name, ":end -->", (char *)NULL);
    a = strstr(page, start.s);
    b = a ? strstr(a, end.s) : NULL;
    if (!b) fail(path, "The page is missing its '%s' or '%s' line.", start.s, end.s);
    a += start.len;
    while (b > a && b[-1] != '\n') b--; /* keep the end line's indent */
    add(&out, page, (size_t)(a - page));
    addall(&out, "\n", content->s, b, (char *)NULL);
    return out;
}

Page home_page(void)
{
    Buf latest = {0};
    Page page;
    int i;
    for (i = 0; i < post_count && i < LATEST; i++) {
        const Post *p = &posts[i];
        addall(&latest, "        <li><time datetime=\"", p->day, "\">", p->day, "</time>", (char *)NULL);
        add_post_link(&latest, BLOG, p, p->title);
        adds(&latest, "</li>\n");
    }
    page.path = HOME_PAGE;
    page.html = fill(read_file(HOME_PAGE), "latest-posts", &latest, HOME_PAGE);
    return page;
}

/* Every blog page is the Blog page with its own name, heading and content. */
static Page make_page(const char *blog, const char *file, const char *kind, const char *title,
                      const char *about, const Buf *heading, const Buf *content)
{
    static const char here[] = "aria-current=\"page\"";
    int first = strcmp(file, "index.html") == 0;
    Buf info = {0}, path = {0}, html = {0};
    const char *p, *next;
    Page page;

    addall(&info, "  <title>", title, " - Frobbly Foundation</title>\n"
           "  <meta name=\"description\" content=\"", about, "\">\n"
           "  <meta property=\"og:type\" content=\"", kind, "\">\n"
           "  <meta property=\"og:title\" content=\"", title, "\">\n"
           "  <meta property=\"og:description\" content=\"", about, "\">\n"
           "  <meta property=\"og:url\" content=\"" SITE BLOG, first ? "" : file, "\">\n", (char *)NULL);
    html = fill(blog, "page-info", &info, BLOG_PAGE);
    html = fill(html.s, "heading", heading, BLOG_PAGE);
    html = fill(html.s, "content", content, BLOG_PAGE);
    if (!first) { /* the Blog tab stays lit, but it leads to another page */
        Buf lit = {0};
        for (p = html.s; (next = strstr(p, here)) != NULL; p = next + strlen(here)) {
            add(&lit, p, (size_t)(next - p));
            adds(&lit, "aria-current=\"true\"");
        }
        adds(&lit, p);
        html = lit;
    }
    addall(&path, BLOG, file, (char *)NULL);
    page.path = path.s;
    page.html = html;
    return page;
}

/* index.html, page-2.html, page-3.html and so on */
static char *list_file(int number)
{
    char name[32];
    Buf b = {0};
    sprintf(name, "page-%d.html", number);
    adds(&b, number == 1 ? "index.html" : name);
    return b.s;
}

/* The Blog page is the folder's own page, so its address needs no file name. */
static const char *list_link(int number)
{
    return number == 1 ? "./" : list_file(number);
}

Page list_page(const char *blog, int number, int pages)
{
    static const char about[] = "Notes, essays, and updates from the Frobbly Foundation.";
    Buf heading = {0}, list = {0}, title = {0};
    char count[64];
    int i;

    sprintf(count, "Page %d of %d", number, pages);
    adds(&title, "Blog");
    if (number > 1) addall(&title, ", ", count, (char *)NULL);
    adds(&heading, "        <h1>Blog</h1>\n"
         "        <p>Engineering notes, deep learning reflections, and project updates from the foundation.</p>\n");

    adds(&list, "    <ul class=\"posts\">\n");
    for (i = (number - 1) * PER_PAGE; i < post_count && i < number * PER_PAGE; i++) {
        const Post *p = &posts[i];
        addall(&list, "      <li><time datetime=\"", p->day, "\">", p->day, "</time>", (char *)NULL);
        add_post_link(&list, "", p, p->title);
        if (*p->summary) addall(&list, "<p>", p->summary, "</p>", (char *)NULL);
        adds(&list, "</li>\n");
    }
    adds(&list, "    </ul>\n");
    if (pages > 1) {
        adds(&list, "    <nav class=\"pager\" aria-label=\"Blog pages\">\n      <div>");
        if (number > 1) add_link(&list, list_link(number - 1), "Newer posts");
        addall(&list, "</div>\n      <div>", count, "</div>\n      <div>", (char *)NULL);
        if (number < pages) add_link(&list, list_link(number + 1), "Older posts");
        adds(&list, "</div>\n    </nav>\n");
    }
    return make_page(blog, list_file(number), "website", title.s, about, &heading, &list);
}

Page post_page(const char *blog, int i)
{
    const Post *p = &posts[i];
    Buf file = {0}, heading = {0}, content = {0};
    addall(&file, p->slug, ".html", (char *)NULL);
    addall(&heading, "        <h1>", p->title, "</h1>\n"
           "        <p class=\"byline\"><time datetime=\"", p->day, "\">", p->day, "</time>, " AUTHOR "</p>\n", (char *)NULL);
    addall(&content, "    <article class=\"sheet post\">\n"
           "          <div class=\"prose\">\n", p->body,
           "          </div>\n"
           "    </article>\n"
           "    <nav class=\"pager\" aria-label=\"More posts\">\n      <div>", (char *)NULL);
    if (i > 0) { adds(&content, "<span>Newer</span> "); add_post_link(&content, "", p - 1, p[-1].title); }
    adds(&content, "</div>\n      <div>");
    add_link(&content, list_link(1), "All posts");
    adds(&content, "</div>\n      <div>");
    if (i + 1 < post_count) { adds(&content, "<span>Older</span> "); add_post_link(&content, "", p + 1, p[1].title); }
    adds(&content, "</div>\n    </nav>\n");
    return make_page(blog, file.s, "article", plain(str(p->title), 1000),
                     *p->summary ? p->summary : "A post from the Frobbly Foundation.", &heading, &content);
}
