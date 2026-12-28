#include "font.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util.h"

#define LINE_SIZE 4096

static int hex_value(char c)
{
	if (c >= '0' && c <= '9')
		return c - '0';
	if (c >= 'A' && c <= 'F')
		return c - 'A' + 10;
	if (c >= 'a' && c <= 'f')
		return c - 'a' + 10;
	return 0;
}

/* Expands one row of hexadecimal digits; the leftmost pixel is the top bit. */
static void decode_row(Glyph *glyph, int row, const char *hex)
{
	unsigned char *cells = glyph->bitmap + (size_t)row * glyph->width;
	int digits = (int)strlen(hex);

	for (int col = 0; col < glyph->width && col / 4 < digits; col++)
		cells[col] = (hex_value(hex[col / 4]) >> (3 - col % 4)) & 1;
}

static int read_bounding_box(Glyph *glyph, const char *values)
{
	int width, height, x, y;

	if (sscanf(values, "%d %d %d %d", &width, &height, &x, &y) != 4 ||
	    width < 0 || height < 0 || width > GLYPH_MAX_SIDE ||
	    height > GLYPH_MAX_SIDE)
		return 0;

	free(glyph->bitmap);
	glyph->width = width;
	glyph->height = height;
	glyph->offset_x = x;
	glyph->offset_y = y;
	glyph->bitmap = xcalloc((size_t)width * height, 1);
	return 1;
}

int font_load_bdf(Font *font, const char *path)
{
	FILE *file = fopen(path, "r");
	Font loaded = { 0 };
	Glyph *glyph = NULL; /* NULL while the current character is unsupported */
	char line[LINE_SIZE];
	int ok = 1;

	if (!file)
		return 0;
	if (!fgets(line, sizeof(line), file) ||
	    strncmp(line, "STARTFONT", 9) != 0) {
		fclose(file);
		return 0;
	}

	loaded.glyphs = xcalloc(FONT_GLYPHS, sizeof(Glyph));
	while (ok && fgets(line, sizeof(line), file)) {
		int code;

		strip_newline(line);
		if (strncmp(line, "FONT ", 5) == 0) {
			free(loaded.name);
			loaded.name = xstrdup(line + 5);
		} else if (sscanf(line, "ENCODING %d", &code) == 1) {
			glyph = code >= 0 && code < FONT_GLYPHS ?
					&loaded.glyphs[code] : NULL;
		} else if (glyph && strncmp(line, "BBX ", 4) == 0) {
			ok = read_bounding_box(glyph, line + 4);
		} else if (glyph && strncmp(line, "DWIDTH ", 7) == 0) {
			glyph->advance = atoi(line + 7);
		} else if (glyph && strcmp(line, "BITMAP") == 0) {
			for (int row = 0; row < glyph->height; row++) {
				if (!fgets(line, sizeof(line), file)) {
					ok = 0;
					break;
				}
				strip_newline(line);
				decode_row(glyph, row, line);
			}
		}
	}
	fclose(file);

	if (ok && loaded.name) {
		*font = loaded;
		return 1;
	}
	font_free(&loaded);
	return 0;
}

void font_copy(Font *dst, const Font *src)
{
	memset(dst, 0, sizeof(*dst));
	if (!src->glyphs)
		return;
	dst->name = xstrdup(src->name);
	dst->glyphs = xmalloc(FONT_GLYPHS * sizeof(Glyph));
	memcpy(dst->glyphs, src->glyphs, FONT_GLYPHS * sizeof(Glyph));
	for (int i = 0; i < FONT_GLYPHS; i++) {
		const Glyph *from = &src->glyphs[i];

		if (from->bitmap) {
			size_t size = (size_t)from->width * from->height;

			dst->glyphs[i].bitmap = xmalloc(size);
			memcpy(dst->glyphs[i].bitmap, from->bitmap, size);
		}
	}
}

void font_free(Font *font)
{
	for (int i = 0; font->glyphs && i < FONT_GLYPHS; i++)
		free(font->glyphs[i].bitmap);
	free(font->glyphs);
	free(font->name);
	memset(font, 0, sizeof(*font));
}

void font_draw_text(const Font *font, Image *img, const char *text, int x,
		    int y, Color color)
{
	for (const char *c = text; *c; c++) {
		const Glyph *glyph = &font->glyphs[(unsigned char)*c];

		for (int row = 0; row < glyph->height; row++) {
			for (int col = 0; col < glyph->width; col++) {
				if (!glyph->bitmap[(size_t)row * glyph->width + col])
					continue;
				image_set_pixel(img, x + glyph->offset_x + col,
						y + glyph->offset_y +
							glyph->height - 1 - row,
						color);
			}
		}
		x += glyph->advance;
	}
}
