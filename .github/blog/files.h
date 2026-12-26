// Copyright 2026 Frobbly Foundation
// SPDX-License-Identifier: Apache-2.0

/* Reading and writing files, and telling you when something is wrong. */

#ifndef FILES_H
#define FILES_H

#include "text.h"

/* The post being worked on, for messages. */
extern const char *current;

/* The ::error line makes GitHub show the message on the file itself. */
void fail(const char *path, const char *fmt, ...);

/* Shows up on GitHub too, but the blog still goes out. */
void warning(const char *path, const char *fmt, ...);
/* Memory, or an error instead of NULL. */
void *grab(void *old, size_t size);
const char *base_name(const char *path);
int is_file(const char *path);
char *read_file(const char *path);
void write_file(const char *path, const Buf *b);

/* What a command prints. Empty when it can't run. */
char *output_of(const char *command);

#endif
