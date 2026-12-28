#ifndef HISTORY_H
#define HISTORY_H

#include "font.h"
#include "image.h"
#include "lsystem.h"

/* Everything a command can change. */
typedef struct {
	Image image;
	LSystem lsystem;
	Font font;
	char *message; /* output of the command that produced this state */
} State;

typedef struct {
	State *items;
	int count;
	int capacity;
} StateStack;

typedef struct {
	State current;
	StateStack undo;
	StateStack redo;
} History;

void state_copy(State *dst, const State *src);
void state_free(State *state);

/* Saves the current state before a change and drops the redo steps. */
void history_checkpoint(History *history);

/* Both return 0 if there is nothing to undo or redo. */
int history_undo(History *history);
int history_redo(History *history);

void history_free(History *history);

#endif
