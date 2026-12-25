// Copyright 2026 Frobbly Foundation
// SPDX-License-Identifier: Apache-2.0

/* A whole note, turned into HTML. */

#ifndef BODY_H
#define BODY_H

#include "text.h"

#define PAD "            " /* lines the posts up with the rest of the page */

char *body_html(const char *text);

#endif
