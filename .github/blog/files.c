// Copyright 2026 Frobbly Foundation
// SPDX-License-Identifier: Apache-2.0

/* Reading and writing files, and telling you when something is wrong. */

#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L /* for popen */
#endif
#include "files.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#define popen _popen
#define pclose _pclose
#endif

const char *current;

void fail(const char *path, const char *fmt, ...)
{
    va_list ap;
    if (path) printf("::error file=%s::", path);
    else printf("::error::");
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    putchar('\n');
    exit(1);
}

void warning(const char *path, const char *fmt, ...)
{
    va_list ap;
    printf("::warning file=%s::", path);
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    putchar('\n');
}

void *grab(void *old, size_t size)
{
    void *p = realloc(old, size);
    if (!p) fail(NULL, "Out of memory.");
    return p;
}

const char *base_name(const char *path)
{
    const char *slash = strrchr(path, '/');
    return slash ? slash + 1 : path;
}

int is_file(const char *path)
{
    FILE *f = fopen(path, "rb");
    int ok = f && fgetc(f) != EOF; /* a folder opens on Linux, but can't be read */
    if (f) fclose(f);
    return ok;
}

char *read_file(const char *path)
{
    Buf b = {0};
    char chunk[4096];
    size_t n;
    FILE *f = fopen(path, "rb");
    if (!f) fail(path, "Can't open this file.");
    add(&b, "", 0);
    while ((n = fread(chunk, 1, sizeof chunk, f)) > 0) add(&b, chunk, n);
    if (ferror(f)) fail(path, "Can't read this file.");
    fclose(f);
    if (memchr(b.s, '\0', b.len)) fail(path, "This isn't plain text. Save it as UTF-8.");
    return strncmp(b.s, "\xEF\xBB\xBF", 3) == 0 ? b.s + 3 : b.s;
}

void write_file(const char *path, const Buf *b)
{
    FILE *f = fopen(path, "wb");
    if (!f) fail(path, "Can't write this file.");
    if (fwrite(b->s, 1, b->len, f) != b->len || fclose(f) != 0) fail(path, "Can't write this file.");
}

char *output_of(const char *command)
{
    Buf b = {0};
    char chunk[4096];
    size_t n;
    FILE *f = popen(command, "r");
    add(&b, "", 0);
    if (!f) return b.s;
    while ((n = fread(chunk, 1, sizeof chunk, f)) > 0) add(&b, chunk, n);
    pclose(f);
    return b.s;
}
