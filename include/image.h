#ifndef IMAGE_H
#define IMAGE_H

#define IMAGE_MAX_SIDE 16384

typedef struct {
	unsigned char r, g, b;
} Color;

/*
 * 24-bit RGB image. Rows are stored top to bottom, but the drawing functions
 * use a mathematical coordinate system with the origin in the bottom-left.
 */
typedef struct {
	int width;
	int height;
	unsigned char *data;
} Image;

/* Both return 1 on success and leave `img` untouched on failure. */
int image_create(Image *img, int width, int height, Color fill);
int image_load_ppm(Image *img, const char *path);

int image_save_ppm(const Image *img, const char *path);
void image_copy(Image *dst, const Image *src);
void image_free(Image *img);

/* Pixels that fall outside the image are ignored. */
void image_set_pixel(Image *img, int x, int y, Color color);

/* Bresenham line between two points, both ends included. */
void image_draw_line(Image *img, int x0, int y0, int x1, int y1, Color color);

#endif
