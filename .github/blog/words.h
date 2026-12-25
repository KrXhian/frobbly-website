// Copyright 2026 Frobbly Foundation
// SPDX-License-Identifier: Apache-2.0

/* The words inside a line: bold, italic, code, links and so on. */

#ifndef WORDS_H
#define WORDS_H

#include "text.h"

void add_inline(Buf *b, Str t);

/* The same, but without links: titles are links already. */
void add_title(Buf *b, Str t);

#endif
