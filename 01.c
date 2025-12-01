#include <limits.h>
#include <stdckdint.h>
#include <stdio.h>
#include <stdlib.h>

constexpr int SIZE = 100;
constexpr int START = 50;
static_assert(SIZE > START, "Dial starts in invalid position");

static unsigned passwd[2];
static int position = START, move;

[[nodiscard]]
static inline bool
rotate()
{
	const div_t d = div(move, SIZE);
	register unsigned acc = abs(d.quot);
	const bool nonzero = position;
	if ((position += d.rem) >= SIZE) {
		position -= SIZE;
		acc++;
	} else if (position <= 0) {
		if (position)
			position += SIZE;
		acc += nonzero;
	}
	return ckd_add(&passwd[1], passwd[1], acc);
}

int
main()
{
	static bool wrap;
	int r;
	char dir;
	while ((r = scanf(" %c%d", &dir, &move)) != EOF) {
		if (r != 2 || !(dir == 'L' || dir == 'R')) {
			fputs("Input format error.\n", stderr);
			return EXIT_FAILURE;
		}
		if (dir == 'L') {
			if (move == INT_MIN) {
				fputs("Move out of range.\n", stderr);
				return EXIT_FAILURE;
			}
			move = -move;
		}
		if (rotate())
			wrap = true;
		if (!position)
			passwd[0]++;
	}
	if (ferror(stdin)) {
		fputs("Input error.\n", stderr);
		return EXIT_FAILURE;
	}
	printf("%u\n%u%s\n", passwd[0], passwd[1], wrap ? " (wrapped)" : "");
	if (passwd[0] != 1139 || passwd[1] != 6684)
		return EXIT_FAILURE;
}
