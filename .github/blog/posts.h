// Copyright 2026 Frobbly Foundation
// SPDX-License-Identifier: Apache-2.0

/* The posts, read from the notes in blogs/posts. */

#ifndef POSTS_H
#define POSTS_H

#include "text.h"

typedef struct {
    const char *path, *text; /* the note, and its words without the properties */
    char *slug;              /* its name in links: my-post */
    char *title, *body, *summary; /* as HTML */
    char day[11];            /* 2026-12-24 */
} Post;

extern Post *posts; /* newest first */
extern int post_count;

/* folder/My Post.md#Part becomes My Post */
Str note_name(Str target);

/* The post a link is about, or NULL. */
const Post *find_post(Str target);

/* Fills posts from the files named on the command line. */
void read_posts(int argc, char **argv);

#endif
