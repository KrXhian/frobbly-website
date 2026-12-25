// Copyright 2026 Frobbly Foundation
// SPDX-License-Identifier: Apache-2.0

/* The pages themselves. */

#ifndef PAGES_H
#define PAGES_H

#include "text.h"

typedef struct { char *path; Buf html; } Page;

/* All of them make a page without saving it yet. blog is the Blog page's HTML. */
Page home_page(void);
Page list_page(const char *blog, int number, int pages); /* the Blog page, or its page 2, 3... */
Page post_page(const char *blog, int i);

#endif
