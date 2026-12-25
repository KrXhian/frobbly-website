// Copyright 2026 Frobbly Foundation
// SPDX-License-Identifier: Apache-2.0

/* Short plain words, for previews and for sharing. */

#ifndef SUMMARY_H
#define SUMMARY_H

#include "text.h"

/* The words in some HTML without its tags, cut to about max bytes. */
char *plain(Str html, size_t max);

/* The first paragraph that has words in it. */
char *summary_of(const char *body);

#endif
