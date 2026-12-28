#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bitcheck.h"
#include "history.h"
#include "turtle.h"
#include "util.h"

static int failures;

#define CHECK(condition)                                                      \
	do {                                                                  \
		if (!(condition)) {                                           \
			printf("FAIL %s:%d: %s\n", __FILE__, __LINE__,        \
			       #condition);                                   \
			failures++;                                           \
		}                                                             \
	} while (0)

static const Color BLACK = { 0, 0, 0 };
static const Color WHITE = { 255, 255, 255 };

static int is_set(const Image *img, int x, int y)
{
	size_t row = img->height - 1 - y;

	return img->data[(row * img->width + x) * 3] == 255;
}

static void test_derive(void)
{
	Rule rules[] = { { 'A', "AB" }, { 'B', "A" } };
	LSystem algae = { "A", 2, rules };
	const char *expected[] = { "A", "AB", "ABA", "ABAAB", "ABAABABA" };

	for (int steps = 0; steps < 5; steps++) {
		char *result = lsystem_derive(&algae, steps);

		CHECK(strcmp(result, expected[steps]) == 0);
		free(result);
	}
}

static void test_derive_limit(void)
{
	Rule rule = { 'F', "FFFFFFFFFF" };
	LSystem growing = { "F", 1, &rule };

	CHECK(lsystem_derive(&growing, 100) == NULL);
}

static void test_line(void)
{
	Image img;

	CHECK(image_create(&img, 5, 5, BLACK));
	image_draw_line(&img, 0, 0, 4, 4, WHITE);
	for (int y = 0; y < 5; y++) {
		for (int x = 0; x < 5; x++)
			CHECK(is_set(&img, x, y) == (x == y));
	}
	image_draw_line(&img, -10, 2, 10, 2, WHITE);
	CHECK(is_set(&img, 0, 2) && is_set(&img, 4, 2));
	image_free(&img);
	CHECK(!image_create(&img, 0, 5, BLACK));
	CHECK(!image_create(&img, 1 << 30, 1 << 30, BLACK));
}

static void test_turtle_branches(void)
{
	Image img;
	TurtlePose start = { 2, 0, 90 };

	image_create(&img, 5, 5, BLACK);
	/* A trunk of two steps, a branch to the left, then back on the trunk. */
	turtle_draw(&img, "FF[+FF]F]", start, 1, 90, WHITE);
	CHECK(is_set(&img, 2, 0) && is_set(&img, 2, 3));
	CHECK(is_set(&img, 0, 2));
	CHECK(!is_set(&img, 3, 2) && !is_set(&img, 0, 3));
	image_free(&img);
}

static void test_deep_brackets(void)
{
	const int depth = 200000;
	char *commands = xcalloc(depth * 2 + 1, 1);
	TurtlePose start = { 0, 0, 0 };
	Image img;

	memset(commands, '[', depth);
	memset(commands + depth, ']', depth);
	image_create(&img, 1, 1, BLACK);
	turtle_draw(&img, commands, start, 1, 1, WHITE);
	image_free(&img);
	free(commands);
}

static void test_history(void)
{
	History history = { 0 };
	Image *img = &history.current.image;

	CHECK(!history_undo(&history) && !history_redo(&history));
	image_create(img, 2, 2, BLACK);

	history_checkpoint(&history);
	image_set_pixel(img, 0, 0, WHITE);
	CHECK(is_set(img, 0, 0));
	CHECK(history_undo(&history) && !is_set(img, 0, 0));
	CHECK(history_redo(&history) && is_set(img, 0, 0));

	/* A new change after an undo drops the redo steps. */
	CHECK(history_undo(&history));
	history_checkpoint(&history);
	CHECK(!history_redo(&history));
	history_free(&history);
}

static void test_bitcheck(void)
{
	Image img;
	Color color = { 0x20, 0, 0 }; /* 0010 0000: one isolated bit */
	FILE *out = tmpfile();
	char line[128] = "";

	image_create(&img, 1, 1, color);
	CHECK(bitcheck_report(&img, out) == 1);
	rewind(out);
	CHECK(fgets(line, sizeof(line), out) != NULL);
	CHECK(strcmp(line, "Warning: pixel at (0, 0) may be read as "
			   "(0, 0, 0)\n") == 0);
	fclose(out);
	image_free(&img);
}

static void test_strip_newline(void)
{
	char line[] = "BITMAP\r\n";

	strip_newline(line);
	CHECK(strcmp(line, "BITMAP") == 0);
}

int main(void)
{
	test_derive();
	test_derive_limit();
	test_line();
	test_turtle_branches();
	test_deep_brackets();
	test_history();
	test_bitcheck();
	test_strip_newline();
	if (failures == 0)
		printf("unit tests: all passed\n");
	return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
