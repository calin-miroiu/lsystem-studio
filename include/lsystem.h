#ifndef LSYSTEM_H
#define LSYSTEM_H

/* Longest string that lsystem_derive() is allowed to build. */
#define LSYSTEM_MAX_LENGTH (64L * 1024 * 1024)

typedef struct {
	char symbol;
	char *replacement;
} Rule;

typedef struct {
	char *axiom;
	int rule_count;
	Rule *rules;
} LSystem;

/*
 * File format: the axiom, the number of rules, then one
 * "<symbol> <replacement>" pair per rule.
 * Returns 1 on success and leaves `sys` untouched on failure.
 */
int lsystem_load(LSystem *sys, const char *path);

/*
 * Applies the rules `steps` times to the axiom. The caller frees the result.
 * Returns NULL if the string would exceed LSYSTEM_MAX_LENGTH.
 */
char *lsystem_derive(const LSystem *sys, int steps);

void lsystem_copy(LSystem *dst, const LSystem *src);
void lsystem_free(LSystem *sys);

#endif
