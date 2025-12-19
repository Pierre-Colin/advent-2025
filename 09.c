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

#define MEASURE(x, y) (((x) >= (y) ? (x) - (y) : (y) - (x)) + 1ul)

struct coord { unsigned long x, y; };
struct rect { unsigned long xmin, xmax, ymin, ymax; };

constexpr size_t SIZE = 512;
static_assert(SIZE >= 500, "Tile array too small.");

static struct coord tiles[SIZE];
static size_t n;

static inline bool
rogrect(const struct coord ul[const static 1],
        const struct coord lr[const static 1])
	[[reproducible]]
{
	// This omits some cases, but those don't seem to happen.
	for (size_t i = 0; i < n; i++) {
		const size_t j = (i + 1) % n;
		unsigned long long xmin, xmax, ymin, ymax;
		if (tiles[i].x <= tiles[j].x) {
			xmin = tiles[i].x;
			xmax = tiles[j].x;
		} else {
			xmin = tiles[j].x;
			xmax = tiles[i].x;
		}
		if (tiles[i].y <= tiles[j].y) {
			ymin = tiles[i].y;
			ymax = tiles[j].y;
		} else {
			ymin = tiles[j].y;
			ymax = tiles[i].y;
		}
		if (ul->x < xmax && lr->x > xmin && ul->y < ymax && lr->y > ymin)
			return false;
	}
	return true;
}

static inline bool
validatetile(const bool wrap)
{
	static bool samey;
	if (wrap) {
		if (n < 2)
			return false;
		if (samey)
			return tiles[n - 1].x == tiles[0].x;
		return tiles[n - 1].y == tiles[0].y;
	}
	// If the tile is already present, fail
	for (register size_t i = 0; i < n; i++)
		if (tiles[i].x == tiles[n].x && tiles[i].y == tiles[n].y)
			return false;
	switch (n) {
	case 1:
		samey = tiles[0].y == tiles[1].y;
		[[fallthrough]];
	case 0: return true;
	default:
		if (tiles[n - 1].x != tiles[n].x
		    && tiles[n - 1].y != tiles[n].y)
			return false;
		if (samey) {
			if (tiles[n - 1].y == tiles[n].y)
				return false;
			samey = false;
		} else {
			if (tiles[n - 1].x == tiles[n].x)
				return false;
			samey = true;
		}
	}
	return true;
}

int
main()
{
	static unsigned long long max[2];
	int r;
	bool samey;
	while ((r = scanf("%lu,%lu", &tiles[n].x, &tiles[n].y)) != EOF) {
		if (r != 2)
			goto fail;
		if (!validatetile(false)) {
			fputs("Input constraint error.\n", stderr);
			return EXIT_FAILURE;
		} else if (++n >= SIZE) {
			fputs("Input too big.\n", stderr);
			return EXIT_FAILURE;
		}
	}
	if (ferror(stdin))
		goto fail;
	if (!validatetile(true)) {
		fputs("Red tiles do not wrap.\n", stderr);
		return EXIT_FAILURE;
	}
	for (size_t i = 0; i < n - 1; i++) {
		for (size_t j = i + 1; j < n; j++) {
			const unsigned long long area =
				MEASURE(tiles[i].x, tiles[j].x) * MEASURE(tiles[i].y, tiles[j].y);
			if (area > max[0])
				max[0] = area;
			struct coord ul = tiles[i], lr = tiles[j];
			if (ul.x > lr.x) {
				const unsigned long t = ul.x;
				ul.x = lr.x;
				lr.x = t;
			}
			if (ul.y > lr.y) {
				const unsigned long t = ul.y;
				ul.y = lr.y;
				lr.y = t;
			}
			if (area > max[1] && rogrect(&ul, &lr))
				max[1] = area;
		}
	}
	printf("%llu\n%llu\n", max[0], max[1]);
	return EXIT_SUCCESS;
fail:
	fputs("Input error.\n", stderr);
	return EXIT_FAILURE;
}
