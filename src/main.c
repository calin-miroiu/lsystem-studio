#include <stdio.h>
#include <stdlib.h>

#include "shell.h"

int main(int argc, char **argv)
{
	FILE *in = stdin;

	if (argc > 2) {
		fprintf(stderr, "Usage: %s [script]\n", argv[0]);
		return EXIT_FAILURE;
	}
	if (argc == 2 && !(in = fopen(argv[1], "r"))) {
		perror(argv[1]);
		return EXIT_FAILURE;
	}
	shell_run(in, stdout);
	if (in != stdin)
		fclose(in);
	return EXIT_SUCCESS;
}
