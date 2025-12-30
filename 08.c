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
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define MANHATTAN_DIST(x, y) ((x) >= (y) ? (x) - (y) : (y) - (x))

struct node { size_t parent, size; };
typedef unsigned long long coord;
struct connection { size_t first, second; coord length; };

constexpr size_t SIZE = 1024;
constexpr coord BOUND = 1000000000ull;
constexpr coord COORD_MAX = ULLONG_MAX;
static_assert(SIZE_MAX >= 500000ul, "Type size_t too small");
static_assert(SIZE >= 1000, "Connection array size too small");
static_assert(SIZE <= ((size_t) 1) << (sizeof (size_t) * CHAR_BIT / 2),
              "Connection array size too big");

// Box coordinates.
static coord boxes[SIZE][3];

// Connections, to be sorted by length.
static struct connection schedule[SIZE * (SIZE - 1) / 2];

// Circuits of connected boxes (union-find).
static struct node circuit[SIZE];

static size_t nbox, ncirc, nsched;

[[nodiscard]]
static inline coord
sqr(const long long x) [[unsequenced]]
{
	return x * x;
}

// Used to sort connections by length.
[[nodiscard]]
static int
conncmp(const void *x, const void *y) [[reproducible]]
{
	const struct connection * const c1 = x, * const c2 = y;
	return (c1->length > c2->length) - (c1->length < c2->length);
}

/* Finds the representative of a box's circuit, creating a shortcut if
   possible.  */
[[nodiscard]]
static inline size_t
find_circuit(const size_t i)
{
	return circuit[i].parent != i ?
		circuit[i].parent = find_circuit(circuit[i].parent) :
		i;
}

// Merges two circuits into one.  Updates ncirc.
static inline void
merge_circuit(size_t i, size_t j)
{
	if ((i = find_circuit(i)) == (j = find_circuit(j)))
		return;
	if (circuit[i].size < circuit[j].size) {
		const size_t t = i;
		i = j;
		j = t;
	}
	circuit[j].parent = i;
	circuit[i].size += circuit[j].size;
	ncirc--;
}

[[nodiscard]]
static inline size_t
prod3circuits()
{
	static size_t largest[3];
	static bool mark[SIZE];
	for (register size_t i = 0; i < nbox; i++) {
		const size_t j = find_circuit(i);
		if (mark[j])
			continue;
		const size_t s = circuit[j].size;
		if (s > largest[2]) {
			if (s > largest[1]) {
				largest[2] = largest[1];
				if (s > largest[0]) {
					largest[1] = largest[0];
					largest[0] = s;
				} else
					largest[1] = s;
			} else
				largest[2] = s;
		}
		mark[j] = true;
	}
	return largest[0] * largest[1] * largest[2];
}

int
main()
{
	// Read puzzle input
	int r;
	while ((r = scanf("%llu,%llu,%llu", &boxes[nbox][0], &boxes[nbox][1],
	                  &boxes[nbox][2])) != EOF) {
		if (r < 3)
			goto fail;
		coord (* const b)[3] = &boxes[nbox];
		if ((*b)[0] > BOUND || (*b)[1] > BOUND || (*b)[2] > BOUND) {
			fputs("Junction box out of bounds.\n", stderr);
			return EXIT_FAILURE;
		} else if (++nbox == SIZE) {
			fputs("Too many junction boxes.\n", stderr);
			return EXIT_FAILURE;
		}
	}
	if (ferror(stdin))
		goto fail;
	// Schedule connections
	for (register size_t i = 0; i < nbox - 1; i++) {
		for (register size_t j = i + 1; j < nbox; j++) {
			const coord (*a)[3] = &boxes[i], (*b)[3] = &boxes[j];
			const coord dx = MANHATTAN_DIST((*a)[0], (*b)[0]);
			const coord dy = MANHATTAN_DIST((*a)[1], (*b)[1]);
			const coord dz = MANHATTAN_DIST((*a)[2], (*b)[2]);
			schedule[nsched++] = (struct connection) {
				i, j, sqr(dx) + sqr(dy) + sqr(dz)
			};
		}
	}
	qsort(schedule, nsched, sizeof (struct connection), conncmp);
	// Initialize union-find
	ncirc = nbox;
	for (register size_t i = 0; i < nbox; i++)
		circuit[i] = (struct node) { .parent = i, .size = 1 };
	size_t it;
	const size_t passes = nbox >= 50 ? 1000 : 10;
	// Part 1
	for (it = 0; it < passes; it++)
		merge_circuit(schedule[it].first, schedule[it].second);
	const size_t p1 = prod3circuits();
	// Part 2
	static unsigned long long prodx;
	while (ncirc > 1) {
		if (it >= sizeof schedule / sizeof (struct connection))
			return EXIT_FAILURE;
		const struct connection * const restrict c = &schedule[it++];
		prodx = boxes[c->first][0] * boxes[c->second][0];
		merge_circuit(c->first, c->second);
	}
	printf("%zu\n%llu\n", p1, prodx);
	return EXIT_SUCCESS;
fail:
	fputs("Input error.\n", stderr);
	return EXIT_FAILURE;
}
