// Copyright 2026 Frobbly Foundation
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     https://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

/* Turns blogs/posts/*.md into the blog: a page for each post, the Blog page
 * that lists them, and the short list on the Home page.
 *
 * GitHub runs this on every push (see workflows/site.yml). TCC runs C straight
 * from the source, so there is no program file to build first. Run it from the
 * main folder:
 *
 *     tcc .github/blog/*.c -run @ blogs/posts/*.md
 *
 * Any other C11 compiler works too.
 *
 * Where things are, from the whole site down to single letters:
 *
 *     config.h    names and numbers you may want to change
 *     pages.c     the Home list, the Blog page and the post pages
 *     summary.c   the short previews
 *     posts.c     reading a note: title, date, draft or not
 *     body.c      a note's blocks: paragraphs, lists, quotes, code
 *     tables.c    tables
 *     languages.c the bar of languages this website is written in
 *     flow.c      simple Mermaid flows
 *     lines.c     telling a heading from a list item from a divider
 *     words.c     bold, italic, code and highlights
 *     links.c     links between posts and to other websites
 *     pictures.c  pictures, and zooming them
 *     files.c     reading, writing and error messages
 *     text.c      text that grows, and other small tools
 *
 * It reads Markdown the way Skillweaver writes it, so a post looks here much as
 * it does in the editor. It lives for a few milliseconds, so memory is handed
 * back by exiting rather than by free().
 */

#include "body.h"
#include "config.h"
#include "files.h"
#include "pages.h"
#include "posts.h"
#include "summary.h"
#include <stdio.h>

int main(int argc, char **argv)
{
    Page *page;
    const char *blog;
    int i, lists, pages = 0;

    read_posts(argc, argv);
    for (i = 0; i < post_count; i++) {
        current = posts[i].path;
        posts[i].body = body_html(posts[i].text);
        posts[i].summary = summary_of(posts[i].body);
    }

    /* Build every page before writing any, so a mistake never leaves the blog half done. */
    lists = (post_count + PER_PAGE - 1) / PER_PAGE;
    page = grab(NULL, sizeof *page * (size_t)(post_count + lists + 1));
    blog = read_file(BLOG_PAGE);
    for (i = 1; i <= lists; i++) page[pages++] = list_page(blog, i, lists);
    for (i = 0; i < post_count; i++) page[pages++] = post_page(blog, i);
    page[pages++] = home_page();
    for (i = 0; i < pages; i++) write_file(page[i].path, &page[i].html);

    printf("%d post(s) on the blog:\n", post_count);
    for (i = 0; i < post_count; i++) printf("  %s  %s\n", posts[i].day, base_name(posts[i].path));
    return 0;
}
