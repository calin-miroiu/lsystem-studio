#ifndef SHELL_H
#define SHELL_H

#include <stdio.h>

/* Runs commands from `in` until EXIT or the end of the input. */
void shell_run(FILE *in, FILE *out);

#endif
