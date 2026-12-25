// Copyright 2026 Frobbly Foundation
// SPDX-License-Identifier: Apache-2.0

/* Telling what kind of line this is. */

#ifndef LINES_H
#define LINES_H

#include "text.h"

size_t indent_of(Str line);

/* Skillweaver gives a block a name by ending it with ^name. Readers don't need it. */
Str without_name(Str t);

/* "## Heading": returns the level, or 0. */
size_t heading(Str line, Str *words);

/* ---, *** or ___ */
int is_divider(Str t);

/* "- item" gives 'u' and "3. item" gives 'o'. */
char list_item(Str t, Str *words, long *number);

#endif
