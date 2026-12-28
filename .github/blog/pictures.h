// Copyright 2026 Frobbly Foundation
// SPDX-License-Identifier: Apache-2.0

/* Pictures: finding the file and writing its address. */

#ifndef PICTURES_H
#define PICTURES_H

#include "text.h"

/* zoom: a click opens the picture big, with buttons to zoom in and out. */
void add_picture(Buf *b, Str src, Str alt, int zoom);

#endif
