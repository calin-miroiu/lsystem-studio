#include "turtle.h"

#include <math.h>
#include <stdlib.h>

#include "util.h"

#define PI 3.14159265358979323846

/* Keeps coordinates in a range where the integer line drawing is safe. */
static int to_pixel(double value)
{
	const double limit = 1e6;

	if (!(value > -limit))
		return (int)-limit;
	if (value > limit)
		return (int)limit;
	return (int)round(value);
}

void turtle_draw(Image *img, const char *commands, TurtlePose start,
		 double step, double turn, Color color)
{
	TurtlePose pose = start;
	size_t capacity = 64;
	size_t depth = 0;
	TurtlePose *saved = xmalloc(capacity * sizeof(TurtlePose));

	for (const char *c = commands; *c; c++) {
		switch (*c) {
		case '+':
			pose.angle += turn;
			break;
		case '-':
			pose.angle -= turn;
			break;
		case '[':
			if (depth == capacity) {
				capacity *= 2;
				saved = xrealloc(saved,
						 capacity * sizeof(TurtlePose));
			}
			saved[depth++] = pose;
			break;
		case ']':
			if (depth > 0)
				pose = saved[--depth];
			break;
		case 'F': {
			double radians = pose.angle * PI / 180.0;
			double x = pose.x + step * cos(radians);
			double y = pose.y + step * sin(radians);

			image_draw_line(img, to_pixel(pose.x), to_pixel(pose.y),
					to_pixel(x), to_pixel(y), color);
			pose.x = x;
			pose.y = y;
			break;
		}
		default:
			break;
		}
	}
	free(saved);
}
