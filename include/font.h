#ifndef FONT_H
#define FONT_H

#include "image.h"

#define FONT_GLYPHS 256
#define GLYPH_MAX_SIDE 1024

typedef struct {
	int width, height;
	int offset_x, offset_y;
	int advance;
	unsigned char *bitmap; /* width * height cells, 1 = filled */
} Glyph;

/* Bitmap font in the BDF format, limited to character codes 0-255. */
typedef struct {
	char *name;
	Glyph *glyphs;
} Font;

/* Returns 1 on success and leaves `font` untouched on failure. */
int font_load_bdf(Font *font, const char *path);
void font_copy(Font *dst, const Font *src);
void font_free(Font *font);

/* Writes `text` with the baseline of the first character at (x, y). */
void font_draw_text(const Font *font, Image *img, const char *text, int x,
		    int y, Color color);

#endif
