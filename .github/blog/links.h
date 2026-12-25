// Copyright 2026 Frobbly Foundation
// SPDX-License-Identifier: Apache-2.0

/* Links: to other posts, to other pages and to other websites. */

#ifndef LINKS_H
#define LINKS_H

#include "posts.h"

/* A link inside this site, written once for each night and animation choice. */
void add_link(Buf *b, const char *href, const char *words);

/* folder is "" from inside blogs/, where the posts link to each other. */
void add_post_link(Buf *b, const char *folder, const Post *p, const char *words);

/* "https:" gives its length, 6. Zero when there is none. */
size_t scheme(Str url);
int is_web(Str url);

/* The three below write what they find at the start of t and return how much of
   t that used up, or 0 when t starts with something else. */

/* [[Another Post]], [[Another Post|these words]] and ![[picture.png]] */
size_t add_note_link(Buf *b, Str t, int picture);

/* [words](address) and ![words](picture) */
size_t add_words_link(Buf *b, Str t, int picture);

/* https://frobbly.org typed on its own */
size_t add_address(Buf *b, Str t);

/* Turned on inside a link, because a link can't hold another link. */
extern int in_link;

#endif
