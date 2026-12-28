#include "image.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util.h"

static size_t byte_count(int width, int height)
{
	return (size_t)width * height * 3;
}

static int valid_size(int width, int height)
{
	return width > 0 && height > 0 && width <= IMAGE_MAX_SIDE &&
	       height <= IMAGE_MAX_SIDE;
}

int image_create(Image *img, int width, int height, Color fill)
{
	if (!valid_size(width, height))
		return 0;

	size_t size = byte_count(width, height);

	img->width = width;
	img->height = height;
	img->data = xmalloc(size);
	for (size_t i = 0; i < size; i += 3) {
		img->data[i] = fill.r;
		img->data[i + 1] = fill.g;
		img->data[i + 2] = fill.b;
	}
	return 1;
}

/* Reads the next number of a PPM header, skipping whitespace and comments. */
static int read_header_int(FILE *file, int *value)
{
	int c = fgetc(file);

	while (c == '#' || isspace(c)) {
		if (c == '#') {
			while (c != '\n' && c != EOF)
				c = fgetc(file);
		} else {
			c = fgetc(file);
		}
	}
	if (c == EOF)
		return 0;
	ungetc(c, file);
	return fscanf(file, "%d", value) == 1;
}

int image_load_ppm(Image *img, const char *path)
{
	FILE *file = fopen(path, "rb");
	char magic[3] = "";
	int width, height, max_value;
	int ok = 0;

	if (!file)
		return 0;

	if (fscanf(file, "%2s", magic) == 1 && strcmp(magic, "P6") == 0 &&
	    read_header_int(file, &width) && read_header_int(file, &height) &&
	    read_header_int(file, &max_value) && max_value == 255 &&
	    valid_size(width, height)) {
		size_t size = byte_count(width, height);
		unsigned char *data = xmalloc(size);

		fgetc(file); /* the single whitespace after the header */
		if (fread(data, 1, size, file) == size) {
			img->width = width;
			img->height = height;
			img->data = data;
			ok = 1;
		} else {
			free(data);
		}
	}
	fclose(file);
	return ok;
}

int image_save_ppm(const Image *img, const char *path)
{
	FILE *file = fopen(path, "wb");

	if (!file)
		return 0;

	size_t size = byte_count(img->width, img->height);
	int ok = fprintf(file, "P6\n%d %d\n255\n", img->width, img->height) > 0 &&
		 fwrite(img->data, 1, size, file) == size;

	return fclose(file) == 0 && ok;
}

void image_copy(Image *dst, const Image *src)
{
	*dst = *src;
	if (src->data) {
		size_t size = byte_count(src->width, src->height);

		dst->data = xmalloc(size);
		memcpy(dst->data, src->data, size);
	}
}

void image_free(Image *img)
{
	free(img->data);
	memset(img, 0, sizeof(*img));
}

void image_set_pixel(Image *img, int x, int y, Color color)
{
	if (x < 0 || x >= img->width || y < 0 || y >= img->height)
		return;

	size_t row = img->height - 1 - y;
	unsigned char *pixel = img->data + (row * img->width + x) * 3;

	pixel[0] = color.r;
	pixel[1] = color.g;
	pixel[2] = color.b;
}

void image_draw_line(Image *img, int x0, int y0, int x1, int y1, Color color)
{
	int dx = abs(x1 - x0);
	int dy = -abs(y1 - y0);
	int step_x = x0 < x1 ? 1 : -1;
	int step_y = y0 < y1 ? 1 : -1;
	int error = dx + dy;

	for (;;) {
		image_set_pixel(img, x0, y0, color);
		if (x0 == x1 && y0 == y1)
			return;

		int doubled = 2 * error;

		if (doubled >= dy) {
			error += dy;
			x0 += step_x;
		}
		if (doubled <= dx) {
			error += dx;
			y0 += step_y;
		}
	}
}
