#include "bitcheck.h"

#include <string.h>

long bitcheck_report(const Image *img, FILE *out)
{
	size_t bits = (size_t)img->width * img->height * 3 * 8;
	unsigned window = 0;
	long warnings = 0;

	for (size_t end = 0; end < bits; end++) {
		unsigned bit = (img->data[end / 8] >> (7 - end % 8)) & 1;

		/* `window` always holds the last four bits. */
		window = ((window << 1) | bit) & 0xF;
		if (end < 3 || (window != 0x2 && window != 0xD))
			continue;

		size_t suspect = end - 1;
		size_t byte = suspect / 8;
		size_t pixel = byte / 3;
		unsigned char rgb[3];

		memcpy(rgb, img->data + pixel * 3, 3);
		rgb[byte % 3] ^= 1u << (7 - suspect % 8);
		fprintf(out,
			"Warning: pixel at (%d, %d) may be read as (%d, %d, %d)\n",
			(int)(pixel % img->width),
			img->height - 1 - (int)(pixel / img->width), rgb[0],
			rgb[1], rgb[2]);
		warnings++;
	}
	return warnings;
}
