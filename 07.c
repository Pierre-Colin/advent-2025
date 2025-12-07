#include <stdckdint.h>
#include <stdio.h>
#include <stdlib.h>

constexpr size_t WIDTH = 192;

int
main()
{
	static unsigned long long timelines[WIDTH];
	static unsigned long long count[2] = { 0, 1 };
	static unsigned long long carry;
	static size_t x = 1;
	static bool wrap;
	register int c;
	while ((c = fgetc(stdin)) != EOF) {
		if (x >= WIDTH) {
			fputs("Input too wide.\n", stderr);
			return EXIT_FAILURE;
		}
		timelines[x] += carry;
		carry = 0ull;
		switch (c) {
		default:
			fprintf(stderr, "Unexpected character %c\n", (char) c);
			return EXIT_FAILURE;
		case '.':
			x++;
			break;
		case 'S':
			timelines[x++] = 1;
			break;
		case '^':
			if (!timelines[x]) {
				x++;
				break;
			}
			count[0]++;
			if (ckd_add(&count[1], count[1], carry = timelines[x]))
				wrap = true;
			timelines[x - 1] += carry;
			timelines[x++] = 0;
			break;
		case '\n':
			x = 1;
		}
	}
	if (ferror(stdin)) {
		fputs("Input error.\n", stderr);
		return EXIT_FAILURE;
	}
	printf("%llu\n%llu%s\n", count[0], count[1], wrap ? " (wrapped)" : "");
	if (count[0] != 1649ull || count[1] != 16937871060075ull)
		return EXIT_FAILURE;
}
