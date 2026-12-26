// Copyright 2026 Frobbly Foundation
// SPDX-License-Identifier: Apache-2.0

/* The bar that shows which languages this website is written in. */

#ifndef LANGUAGES_H
#define LANGUAGES_H

#include "text.h"

/* In a note, it's a code block named languages, with the words to go above it:

       ```languages
       Languages
       ```
*/
void add_languages(Buf *b, Str words);

#endif
