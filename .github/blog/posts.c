// Copyright 2026 Frobbly Foundation
// SPDX-License-Identifier: Apache-2.0

/* Reads the notes: their properties, titles, dates and names. */

#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L /* for popen */
#endif
#include "posts.h"
#include "files.h"
#include "lines.h"
#include "words.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#define popen _popen
#define pclose _pclose
#endif

Post *posts;
int post_count;

/* "My Post" becomes my-post */
static char *slug_of(Str name)
{
    Buf b = {0};
    add(&b, "", 0);
    for (; name.len; name.s++, name.len--) {
        char c = lower(name.s[0]);
        if (is_alnum(c)) add(&b, &c, 1);
        else if (c != '\'' && b.len && b.s[b.len - 1] != '-') adds(&b, "-");
    }
    if (b.len && b.s[b.len - 1] == '-') b.s[--b.len] = '\0';
    return b.s;
}

Str note_name(Str target)
{
    size_t i, from = 0;
    target = trim(part(target, 0, find(target, 0, '#')));
    for (i = 0; i < target.len; i++) if (target.s[i] == '/' || target.s[i] == '\\') from = i + 1;
    target = part(target, from, target.len);
    if (target.len > 3 && starts(part(target, target.len - 3, target.len), ".md")) target.len -= 3;
    return target;
}

const Post *find_post(Str target)
{
    const char *slug = slug_of(note_name(target));
    int i;
    for (i = 0; i < post_count; i++) if (*slug && strcmp(posts[i].slug, slug) == 0) return &posts[i];
    return NULL;
}

static int valid_day(Str d)
{
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int i, y, m, day, leap;
    if (d.len != 10) return 0;
    for (i = 0; i < 10; i++)
        if (i == 4 || i == 7 ? d.s[i] != '-' : !is_digit(d.s[i])) return 0;
    y = (d.s[0] - '0') * 1000 + (d.s[1] - '0') * 100 + (d.s[2] - '0') * 10 + (d.s[3] - '0');
    m = (d.s[5] - '0') * 10 + (d.s[6] - '0');
    day = (d.s[8] - '0') * 10 + (d.s[9] - '0');
    leap = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
    return y > 0 && m >= 1 && m <= 12 && day >= 1 && day <= days[m - 1] + (m == 2 && leap);
}

/* The day the file was first committed, or today if it isn't in Git yet. */
static void first_commit_day(const char *path, char day[11])
{
    Buf cmd = {0};
    char line[64];
    time_t now = time(NULL);
    FILE *git;

    strftime(day, 11, "%Y-%m-%d", localtime(&now));
    /* read_post has already refused any file name a shell could misread */
    addall(&cmd, "git --literal-pathspecs log --follow --diff-filter=A --format=%as -- \"", path, "\"", (char *)NULL);
    git = popen(cmd.s, "r");
    if (!git) return;
    while (fgets(line, sizeof line, git)) { /* newest first, so the last one wins */
        Str d;
        d.s = line;
        d.len = strlen(line);
        d = trim(d);
        if (valid_day(d)) memcpy(day, d.s, 10);
    }
    pclose(git);
}

/* The words of a property: "quoted", 'quoted' or plain, perhaps with a # note. */
static Str property(Str t)
{
    Buf b = {0};
    char quote;
    size_t i;
    t = trim(t);
    if (!t.len || (t.s[0] != '"' && t.s[0] != '\'')) {
        for (i = 0; i < t.len; i++) if (t.s[i] == '#' && (!i || is_space(t.s[i - 1]))) break;
        return trim(part(t, 0, i));
    }
    quote = t.s[0];
    add(&b, "", 0);
    for (i = 1; i < t.len; i++) {
        if (i + 1 < t.len && ((quote == '"' && t.s[i] == '\\') || (quote == '\'' && t.s[i] == '\'' && t.s[i + 1] == '\''))) i++;
        else if (t.s[i] == quote) break;
        add(&b, t.s + i, 1);
    }
    return trim(str(b.s));
}

/* Reads one post. Returns 0 for a draft or an empty note. Its words are turned
   into HTML later, when every post is known and links between them can be made. */
static int read_post(const char *path, Post *post)
{
    static const char *const names[] = {"title:", "date:", "draft:"};
    const char *text = read_file(path), *body = text, *c;
    Str line = {"", 0}, first = {"", 0}, field[3] = {{"", 0}, {"", 0}, {"", 0}};
    Buf title = {0};
    int i, found = 0;

    current = path;
    for (c = path; *c; c++)
        if (strchr("\"$`\\%", *c) || (unsigned char)*c < ' ')
            fail(path, "Leave \" $ ` \\ and %% out of the file name.");

    /* The properties, between two --- lines */
    if (next_line(&text, &line) && trim(line).len == 3 && starts(line, "---")) {
        while (next_line(&text, &line)) {
            if (trim(line).len == 3 && (starts(line, "---") || starts(line, "..."))) {
                if (found) body = text;
                break;
            }
            if (!is_space(line.len ? line.s[0] : ' ') && line.s[0] != '#' && find(line, 0, ':') < line.len) found = 1;
            for (i = 0; i < 3; i++)
                if (starts(line, names[i])) field[i] = property(part(line, strlen(names[i]), line.len));
        }
        if (body != text) field[0].len = field[1].len = field[2].len = 0;
    }
    if (starts(field[2], "true") || starts(field[2], "yes")) return 0;

    /* A big heading on top is the title too, unless the properties have another */
    for (text = body; next_line(&text, &line) && !trim(line).len; ) {}
    add(&title, "", 0);
    if (heading(trim(line), &first) == 1 && first.len
        && (!field[0].len || (field[0].len == first.len && memcmp(field[0].s, first.s, first.len) == 0))) {
        add_title(&title, first);
        body = text;
    } else {
        Str name = str(base_name(path));
        add_safe(&title, field[0].len ? field[0] : part(name, 0, name.len - 3));
    }

    for (c = body; is_space(*c); c++) {}
    if (!*c) {
        warning(path, "This note is empty, so it isn't on the blog yet.");
        return 0;
    }

    if (!field[1].len) first_commit_day(path, post->day);
    else if (field[1].len >= 10 && valid_day(part(field[1], 0, 10))
             && (field[1].len == 10 || lower(field[1].s[10]) == 't' || is_space(field[1].s[10])))
        memcpy(post->day, field[1].s, 10);
    else fail(path, "The date '%.*s' should look like 2026-12-24.", (int)field[1].len, field[1].s);

    post->slug = slug_of(note_name(str(path)));
    if (!*post->slug) fail(path, "The file name needs at least one letter or number (a-z, 0-9).");
    if (strcmp(post->slug, "index") == 0 || (strncmp(post->slug, "page-", 5) == 0 && !post->slug[5 + strspn(post->slug + 5, "0123456789")]))
        fail(path, "The blog needs the name '%s' for its own pages. Rename this file.", post->slug);
    post->path = path;
    post->title = title.s;
    post->text = body;
    return 1;
}

static int newest_first(const void *a, const void *b)
{
    const Post *x = a, *y = b;
    int days = strcmp(y->day, x->day);
    return days ? days : strcmp(x->slug, y->slug);
}

void read_posts(int argc, char **argv)
{
    int i, j;
    posts = grab(NULL, sizeof *posts * (size_t)(argc > 0 ? argc : 1));
    for (i = 1; i < argc; i++) {
        const char *name = base_name(argv[i]);
        size_t len = strlen(name);
        if (name[0] == '_') continue; /* a draft */
        if (len < 4 || strcmp(name + len - 3, ".md") != 0) fail(argv[i], "Posts are .md files.");
        memset(&posts[post_count], 0, sizeof *posts);
        post_count += read_post(argv[i], &posts[post_count]);
    }
    if (!post_count) fail(NULL, "There are no posts in blogs/posts yet.");
    qsort(posts, (size_t)post_count, sizeof *posts, newest_first);

    for (i = 0; i < post_count; i++)
        for (j = 0; j < i; j++)
            if (strcmp(posts[j].slug, posts[i].slug) == 0)
                fail(posts[i].path, "Another post already uses the link '%s'. Rename this file.", posts[i].slug);
}
