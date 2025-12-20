/* Copyright 2025 Pierre Colin

   Licensed under the Apache License, Version 2.0 (the "License");
   you may not use this file except in compliance with the License.
   You may obtain a copy of the License at

       http://www.apache.org/licenses/LICENSE-2.0

   Unless required by applicable law or agreed to in writing, software
   distributed under the License is distributed on an "AS IS" BASIS,
   WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
   See the License for the specific language governing permissions and
   limitations under the License. */
#include <limits.h>
#include <stdckdint.h>
#include <stdio.h>
#include <stdlib.h>

constexpr int SIZE = 100;
constexpr int START = 50;
static_assert(SIZE > START, "Dial starts in invalid position");

static unsigned passwd[2];
static int move;
static bool wrap;

/* Rotate the dial.  Object move represents the movement.  Updates passwd[1]
   and returns whether or not wraparound occurred. */
[[nodiscard]]
static inline bool
rotate()
{
	static int position = START;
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
	if (ckd_add(&passwd[1], passwd[1], acc))
		wrap = true;
	return !position;
}

int
main()
{
	int r;
	char dir;
	while ((r = scanf(" %c%d", &dir, &move)) != EOF) {
		if (r != 2 || dir != 'L' && dir != 'R') {
			fputs("Input format error.\n", stderr);
			return EXIT_FAILURE;
		}
		if (dir == 'L') {
			if (move <= INT_MIN) {
				fputs("Move out of range.\n", stderr);
				return EXIT_FAILURE;
			}
			move = -move;
		}
		if (rotate())
			passwd[0]++;
	}
	if (ferror(stdin)) {
		fputs("Input error.\n", stderr);
		return EXIT_FAILURE;
	}
	printf("%u\n%u%s\n", passwd[0], passwd[1], wrap ? " (wrapped)" : "");
}
