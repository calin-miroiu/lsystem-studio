#ifndef BITCHECK_H
#define BITCHECK_H

#include <stdio.h>

#include "image.h"

/*
 * Reads the pixel data as one long bit string and reports every place where
 * a lone bit is easy to misread: 0010 (may be read as 0000) and 1101 (may be
 * read as 1111). Prints one warning per match and returns their number.
 */
long bitcheck_report(const Image *img, FILE *out);

#endif
