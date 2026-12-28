#include "history.h"

#include <stdlib.h>
#include <string.h>

#include "util.h"

void state_copy(State *dst, const State *src)
{
	image_copy(&dst->image, &src->image);
	lsystem_copy(&dst->lsystem, &src->lsystem);
	font_copy(&dst->font, &src->font);
	dst->message = src->message ? xstrdup(src->message) : NULL;
}

void state_free(State *state)
{
	image_free(&state->image);
	lsystem_free(&state->lsystem);
	font_free(&state->font);
	free(state->message);
	state->message = NULL;
}

/* Takes ownership of `state`. */
static void stack_push(StateStack *stack, State state)
{
	if (stack->count == stack->capacity) {
		stack->capacity = stack->capacity ? stack->capacity * 2 : 4;
		stack->items = xrealloc(stack->items,
					stack->capacity * sizeof(State));
	}
	stack->items[stack->count++] = state;
}

static void stack_clear(StateStack *stack)
{
	while (stack->count > 0)
		state_free(&stack->items[--stack->count]);
}

void history_checkpoint(History *history)
{
	State snapshot;

	state_copy(&snapshot, &history->current);
	stack_push(&history->undo, snapshot);
	stack_clear(&history->redo);
}

/* Moves states between the stacks, so undo and redo never copy any data. */
static int step(History *history, StateStack *from, StateStack *to)
{
	if (from->count == 0)
		return 0;
	stack_push(to, history->current);
	history->current = from->items[--from->count];
	return 1;
}

int history_undo(History *history)
{
	return step(history, &history->undo, &history->redo);
}

int history_redo(History *history)
{
	return step(history, &history->redo, &history->undo);
}

void history_free(History *history)
{
	state_free(&history->current);
	stack_clear(&history->undo);
	stack_clear(&history->redo);
	free(history->undo.items);
	free(history->redo.items);
	memset(history, 0, sizeof(*history));
}
