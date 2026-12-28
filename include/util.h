#ifndef UTIL_H
#define UTIL_H

#include <stddef.h>

/* Allocation helpers that stop the program instead of returning NULL. */
void *xmalloc(size_t size);
void *xcalloc(size_t count, size_t size);
void *xrealloc(void *ptr, size_t size);
char *xstrdup(const char *s);

/* Removes any trailing '\n' and '\r' characters. */
void strip_newline(char *line);

#endif
