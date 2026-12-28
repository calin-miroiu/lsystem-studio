#include "shell.h"

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#include "bitcheck.h"
#include "history.h"
#include "turtle.h"
#include "util.h"

#define NAME_SIZE 255
#define TEXT_SIZE 1000
#define MESSAGE_SIZE 8192

typedef struct {
	FILE *in;
	FILE *out;
	History history;
} Shell;

typedef struct {
	const char *name;
	void (*run)(Shell *shell);
} Command;

static void skip_line(Shell *shell)
{
	int c;

	do {
		c = fgetc(shell->in);
	} while (c != '\n' && c != EOF);
}

static void invalid_arguments(Shell *shell)
{
	skip_line(shell);
	fprintf(shell->out, "Invalid arguments\n");
}

/* Prints a message and stores it in the state, so that REDO can repeat it. */
static void report(Shell *shell, const char *format, ...)
{
	char message[MESSAGE_SIZE];
	va_list args;

	va_start(args, format);
	vsnprintf(message, sizeof(message), format, args);
	va_end(args);

	free(shell->history.current.message);
	shell->history.current.message = xstrdup(message);
	fprintf(shell->out, "%s\n", message);
}

static int read_name(Shell *shell, char *name)
{
	return fscanf(shell->in, "%254s", name) == 1;
}

static int read_color(Shell *shell, Color *color)
{
	int r, g, b;

	if (fscanf(shell->in, "%d %d %d", &r, &g, &b) != 3)
		return 0;
	color->r = (unsigned char)r;
	color->g = (unsigned char)g;
	color->b = (unsigned char)b;
	return 1;
}

static void run_new(Shell *shell)
{
	Image image;
	Color fill;
	int width, height;

	if (fscanf(shell->in, "%d %d", &width, &height) != 2 ||
	    !read_color(shell, &fill) ||
	    !image_create(&image, width, height, fill)) {
		invalid_arguments(shell);
		return;
	}
	history_checkpoint(&shell->history);
	image_free(&shell->history.current.image);
	shell->history.current.image = image;
	report(shell, "Created image %dx%d", width, height);
}

static void run_load(Shell *shell)
{
	char name[NAME_SIZE] = "";
	Image image;

	if (!read_name(shell, name) || !image_load_ppm(&image, name)) {
		fprintf(shell->out, "Failed to load %s\n", name);
		return;
	}
	history_checkpoint(&shell->history);
	image_free(&shell->history.current.image);
	shell->history.current.image = image;
	report(shell, "Loaded %s (PPM image %dx%d)", name, image.width,
	       image.height);
}

static void run_save(Shell *shell)
{
	char name[NAME_SIZE] = "";
	const Image *image = &shell->history.current.image;

	if (!read_name(shell, name))
		return;
	if (!image->data)
		fprintf(shell->out, "No image loaded\n");
	else if (image_save_ppm(image, name))
		fprintf(shell->out, "Saved %s\n", name);
	else
		fprintf(shell->out, "Failed to save %s\n", name);
}

static void run_lsystem(Shell *shell)
{
	char name[NAME_SIZE] = "";
	LSystem loaded;

	if (!read_name(shell, name) || !lsystem_load(&loaded, name)) {
		fprintf(shell->out, "Failed to load %s\n", name);
		return;
	}
	history_checkpoint(&shell->history);
	lsystem_free(&shell->history.current.lsystem);
	shell->history.current.lsystem = loaded;
	report(shell, "Loaded %s (L-system with %d rules)", name,
	       loaded.rule_count);
}

static void run_derive(Shell *shell)
{
	int steps;

	if (fscanf(shell->in, "%d", &steps) != 1) {
		invalid_arguments(shell);
		return;
	}
	if (!shell->history.current.lsystem.axiom) {
		fprintf(shell->out, "No L-system loaded\n");
		return;
	}

	char *result = lsystem_derive(&shell->history.current.lsystem, steps);

	fprintf(shell->out, "%s\n", result ? result : "Derivation too long");
	free(result);
}

static void run_turtle(Shell *shell)
{
	State *current = &shell->history.current;
	TurtlePose start;
	double step, turn;
	int steps;
	Color color;

	if (fscanf(shell->in, "%lf %lf %lf %lf %lf %d", &start.x, &start.y,
		   &step, &start.angle, &turn, &steps) != 6 ||
	    !read_color(shell, &color)) {
		invalid_arguments(shell);
		return;
	}
	if (!current->image.data) {
		fprintf(shell->out, "No image loaded\n");
		return;
	}
	if (!current->lsystem.axiom) {
		fprintf(shell->out, "No L-system loaded\n");
		return;
	}

	char *commands = lsystem_derive(&current->lsystem, steps);

	if (!commands) {
		fprintf(shell->out, "Derivation too long\n");
		return;
	}
	history_checkpoint(&shell->history);
	turtle_draw(&current->image, commands, start, step, turn, color);
	free(commands);
	report(shell, "Drawing done");
}

static void run_font(Shell *shell)
{
	char name[NAME_SIZE] = "";
	Font font;

	if (!read_name(shell, name) || !font_load_bdf(&font, name)) {
		fprintf(shell->out, "Failed to load %s\n", name);
		return;
	}
	history_checkpoint(&shell->history);
	font_free(&shell->history.current.font);
	shell->history.current.font = font;
	report(shell, "Loaded %s (bitmap font %s)", name, font.name);
}

static void run_type(Shell *shell)
{
	State *current = &shell->history.current;
	char text[TEXT_SIZE];
	Color color;
	int x, y;

	if (fscanf(shell->in, " \"%999[^\"\n]\"", text) != 1 ||
	    fscanf(shell->in, "%d %d", &x, &y) != 2 ||
	    !read_color(shell, &color)) {
		invalid_arguments(shell);
		return;
	}
	if (!current->image.data) {
		fprintf(shell->out, "No image loaded\n");
		return;
	}
	if (!current->font.glyphs) {
		fprintf(shell->out, "No font loaded\n");
		return;
	}
	history_checkpoint(&shell->history);
	font_draw_text(&current->font, &current->image, text, x, y, color);
	report(shell, "Text written");
}

static void run_bitcheck(Shell *shell)
{
	if (shell->history.current.image.data)
		bitcheck_report(&shell->history.current.image, shell->out);
	else
		fprintf(shell->out, "No image loaded\n");
}

static void run_undo(Shell *shell)
{
	if (!history_undo(&shell->history))
		fprintf(shell->out, "Nothing to undo\n");
}

static void run_redo(Shell *shell)
{
	if (!history_redo(&shell->history))
		fprintf(shell->out, "Nothing to redo\n");
	else if (shell->history.current.message)
		fprintf(shell->out, "%s\n", shell->history.current.message);
}

static const Command commands[] = {
	{ "NEW", run_new },	      { "LOAD", run_load },
	{ "SAVE", run_save },	      { "LSYSTEM", run_lsystem },
	{ "DERIVE", run_derive },     { "TURTLE", run_turtle },
	{ "FONT", run_font },	      { "TYPE", run_type },
	{ "BITCHECK", run_bitcheck }, { "UNDO", run_undo },
	{ "REDO", run_redo },
};

void shell_run(FILE *in, FILE *out)
{
	Shell shell = { .in = in, .out = out };
	const size_t count = sizeof(commands) / sizeof(commands[0]);
	char name[NAME_SIZE] = "";

	while (fscanf(in, "%254s", name) == 1 && strcmp(name, "EXIT") != 0) {
		size_t i = 0;

		while (i < count && strcmp(commands[i].name, name) != 0)
			i++;
		if (i < count) {
			commands[i].run(&shell);
		} else {
			skip_line(&shell);
			fprintf(out, "Invalid command\n");
		}
	}
	history_free(&shell.history);
}
