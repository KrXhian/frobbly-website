// Copyright 2026 Frobbly Foundation
// SPDX-License-Identifier: Apache-2.0

/* Simple Mermaid flows, drawn without JavaScript. */

#ifndef FLOW_H
#define FLOW_H

#include "text.h"

/* It draws steps that follow each other, however they are spread over the lines:

       ```mermaid
       flowchart TD
         A[Write a note] --> B[Push it]
         B --> C[Read it]
       ```

   Returns 0, and writes nothing, for anything else Mermaid can do. */
int add_flow(Buf *b, const Str *line, size_t from, size_t to);

#endif
