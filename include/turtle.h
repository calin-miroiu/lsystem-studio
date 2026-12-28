#ifndef TURTLE_H
#define TURTLE_H

#include "image.h"

typedef struct {
	double x;
	double y;
	double angle; /* degrees, counter-clockwise from the x axis */
} TurtlePose;

/*
 * Walks through `commands` and draws on `img`:
 *   F      move forward by `step`, drawing a line
 *   + / -  turn left / right by `turn` degrees
 *   [ / ]  save / restore the current pose
 * Every other symbol is ignored.
 */
void turtle_draw(Image *img, const char *commands, TurtlePose start,
		 double step, double turn, Color color);

#endif
