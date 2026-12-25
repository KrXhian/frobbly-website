// Copyright 2026 Frobbly Foundation
// SPDX-License-Identifier: Apache-2.0

/* Tables, typed as | rows | of | cells |. */

#ifndef TABLES_H
#define TABLES_H

#include "text.h"

/* How many lines the table that starts here takes up, or 0 if there isn't one. */
size_t table_rows(const Str *line, size_t left);
void add_table(Buf *b, const Str *line, size_t rows);

#endif
