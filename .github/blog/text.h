// Copyright 2026 Frobbly Foundation
// SPDX-License-Identifier: Apache-2.0

/* Text that grows (Buf) and pieces of text (Str), with the small tools for both. */

#ifndef TEXT_H
#define TEXT_H

#ifdef _WIN32
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <stddef.h>

typedef struct { char *s; size_t len, cap; } Buf;
typedef struct { const char *s; size_t len; } Str; /* doesn't end in \0 */

void add(Buf *b, const char *s, size_t n);
void adds(Buf *b, const char *s);

/* Adds each string up to the NULL that ends the list. */
void addall(Buf *b, ...);
/* With <, >, & and quotes made safe for HTML. */
void add_safe(Buf *b, Str t);
int is_space(char c);
int is_digit(char c);
char lower(char c);
int is_alnum(char c);
Str str(const char *s);
Str part(Str t, size_t from, size_t to);
Str trim(Str t);

/* Position of the first c at or after i, or t.len. */
size_t find(Str t, size_t i, char c);

/* word must be lowercase; t can be either. */
int starts(Str t, const char *word);
size_t count(Str t, char c);

/* How many times c repeats at the start of t. */
size_t run_of(Str t, char c);

/* Takes the next line off the front of *text. Returns 0 when there are none. */
int next_line(const char **text, Str *line);

#endif
