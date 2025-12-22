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
#include <stdio.h>
#include <stdlib.h>

#define ACCESSIBLE_ROLL(x, y) (rolls[y][x] && adj[y][x] < 4)

struct dim { size_t w, h; };

constexpr size_t SIDE = 240;
static_assert(SIDE >= 144, "Matrix side too small");

// Subscripting starts at 1 so we don't need bound checks.

// Presence of a roll
static bool rolls[SIDE][SIDE];

// Number of adjacent rolls
static char adj[SIDE][SIDE];

// Area that's actially used.
static struct dim size = { .w = 1, .h = 1 };

// Places a roll.  Updates adj.
static inline void
place(const size_t x)
{
	rolls[size.h][x] = true;
	const size_t l = x - 1, r = x + 1, u = size.h - 1, d = size.h + 1;
	adj[u][l]++;
	adj[u][x]++;
	adj[u][r]++;
	adj[size.h][l]++;
	adj[size.h][r]++;
	adj[d][l]++;
	adj[d][x]++;
	adj[d][r]++;
}

// Counts accessible rolls
[[nodiscard]]
static inline size_t
accessible()
{
	static size_t total;
	for (static size_t y = 1; y < size.h; y++)
		for (register size_t x = 1; x < size.w; x++)
			if (ACCESSIBLE_ROLL(x, y))
				total++;
	return total;
}

// Removes a roll.  Updates adj.
static inline void
rmroll(const size_t x, const size_t y)
{
	rolls[y][x] = false;
	const size_t l = x - 1, r = x + 1, u = y - 1, d = y + 1;
	adj[u][l]--;
	adj[u][x]--;
	adj[u][r]--;
	adj[y][l]--;
	adj[y][r]--;
	adj[d][l]--;
	adj[d][x]--;
	adj[d][r]--;
}

// Removes all accessible rolls.  Counts how many were removed.
[[nodiscard]]
static inline size_t
rmall()
{
	static size_t total;
	register bool removed;
	do {
		removed = false;
		for (register size_t y = 1; y < size.h; y++)
			for (register size_t x = 1; x < size.w; x++)
				if (ACCESSIBLE_ROLL(x, y)) {
					rmroll(x, y);
					total++;
					removed = true;
				}
	} while (removed);
	return total;
}

int
main()
{
	static size_t x = 1;
	int c;
	while ((c = fgetc(stdin)) != EOF) {
		if (c == '\n' && x) {
			if (x > size.w)
				size.w = x;
			x = 1;
			if (++size.h >= SIDE - 1) {
				fputs("Input too high.\n", stderr);
				return EXIT_FAILURE;
			}
		} else {
			if (x >= SIDE - 1) {
				fputs("Input too wide.\n", stderr);
				return EXIT_FAILURE;
			}
			if (c == '@')
				place(x++);
			else
				x++;
		}
	}
	if (ferror(stdin)) {
		fputs("Puzzle input error.\n", stderr);
		return EXIT_FAILURE;
	}
	if (x)
		size.h++;
	const size_t acc = accessible();
	printf("%zu\n%zu\n", acc, rmall());
}
