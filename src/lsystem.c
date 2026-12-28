#include "lsystem.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util.h"

#define TOKEN_SIZE 5000

static const char *find_replacement(const LSystem *sys, char symbol)
{
	for (int i = 0; i < sys->rule_count; i++) {
		if (sys->rules[i].symbol == symbol)
			return sys->rules[i].replacement;
	}
	return NULL;
}

int lsystem_load(LSystem *sys, const char *path)
{
	FILE *file = fopen(path, "r");
	LSystem loaded = { 0 };
	char token[TOKEN_SIZE];
	int count;
	int ok = 0;

	if (!file)
		return 0;

	if (fscanf(file, "%4999s", token) == 1) {
		loaded.axiom = xstrdup(token);
		/* A symbol is one byte, so 256 rules cover every case. */
		ok = fscanf(file, "%d", &count) == 1 && count >= 0 && count <= 256;
	}
	if (ok)
		loaded.rules = xcalloc(count, sizeof(Rule));
	for (int i = 0; ok && i < count; i++) {
		Rule *rule = &loaded.rules[i];

		ok = fscanf(file, " %c %4999s", &rule->symbol, token) == 2;
		if (ok) {
			rule->replacement = xstrdup(token);
			loaded.rule_count++;
		}
	}
	fclose(file);

	if (ok)
		*sys = loaded;
	else
		lsystem_free(&loaded);
	return ok;
}

char *lsystem_derive(const LSystem *sys, int steps)
{
	char *current = xstrdup(sys->axiom);

	for (int step = 0; step < steps; step++) {
		/* First pass: measure, so the buffer is allocated only once. */
		size_t length = 0;

		for (const char *c = current; *c; c++) {
			const char *replacement = find_replacement(sys, *c);

			length += replacement ? strlen(replacement) : 1;
			if (length > LSYSTEM_MAX_LENGTH) {
				free(current);
				return NULL;
			}
		}

		/* Second pass: write. */
		char *next = xmalloc(length + 1);
		char *out = next;

		for (const char *c = current; *c; c++) {
			const char *replacement = find_replacement(sys, *c);

			if (replacement) {
				size_t size = strlen(replacement);

				memcpy(out, replacement, size);
				out += size;
			} else {
				*out++ = *c;
			}
		}
		*out = '\0';
		free(current);
		current = next;
	}
	return current;
}

void lsystem_copy(LSystem *dst, const LSystem *src)
{
	memset(dst, 0, sizeof(*dst));
	if (!src->axiom)
		return;
	dst->axiom = xstrdup(src->axiom);
	dst->rule_count = src->rule_count;
	dst->rules = xcalloc(src->rule_count, sizeof(Rule));
	for (int i = 0; i < src->rule_count; i++) {
		dst->rules[i].symbol = src->rules[i].symbol;
		dst->rules[i].replacement = xstrdup(src->rules[i].replacement);
	}
}

void lsystem_free(LSystem *sys)
{
	for (int i = 0; i < sys->rule_count; i++)
		free(sys->rules[i].replacement);
	free(sys->rules);
	free(sys->axiom);
	memset(sys, 0, sizeof(*sys));
}
