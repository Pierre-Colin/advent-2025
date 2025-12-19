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
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

constexpr size_t MAX_SHAPES = 6u;
constexpr size_t MAX_TREES = 1024u;
constexpr size_t MAX_SPACE = 50u;

struct shape { bool d[3][3], r[8]; size_t a; };
struct tree { size_t w, h; unsigned s[MAX_SHAPES]; };

struct btp {
	bool empty;
	size_t n, x, y;
	int a;
};

static struct shape shapes[MAX_SHAPES];
static struct tree trees[MAX_TREES];
static size_t nshapes, ntrees;

static bool space[MAX_SPACE][MAX_SPACE];
static bool spacetest_marked[MAX_SPACE][MAX_SPACE];

static bool
canfit(const bool (*s)[3][3], const size_t x, const size_t y)
	[[reproducible]]
{
	assert(x + 2 < MAX_SPACE);
	assert(y + 2 < MAX_SPACE);
	for (register size_t i = 0; i < 3; i++)
		for (register size_t j = 0; j < 3; j++)
			if (space[y + i][x + j] && (*s)[i][j])
				return false;
	return true;
}

static void
setplaced(const bool (*s)[3][3], const size_t x, const size_t y, const bool p)
{
	assert(x + 2 < MAX_SPACE);
	assert(y + 2 < MAX_SPACE);
	for (register size_t i = 0; i < 3; i++)
		for (register size_t j = 0; j < 3; j++)
			if ((*s)[i][j])
				space[y + i][x + j] = p;
}

static void
flip(bool (*s)[3][3])
{
	for (register size_t i = 0; i < 3; i++) {
		const bool temp = (*s)[i][0];
		(*s)[i][0] = (*s)[i][2];
		(*s)[i][2] = temp;
	}
}

static void
rotate(bool (*s)[3][3])
{
	bool buf[3][3];
	for (register size_t i = 0; i < 3; i++)
		for (register size_t j = 0; j < 3; j++)
			buf[j][2 - i] = (*s)[i][j];
	memcpy(s, buf, sizeof buf);
}

static inline bool
shapeeq(const bool (*lhs)[3][3], const bool (*rhs)[3][3])
	[[reproducible]]
{
	// memcmp is unfit due to padding bits
	for (register size_t y = 0; y < 3; y++)
		for (register size_t x = 0; x < 3; x++)
			if ((*lhs)[y][x] != (*rhs)[y][x])
				return false;
	return true;
}

static void
markredundancies(struct shape s[const static 1]) [[reproducible]]
{
	bool buf[8][3][3];
	memcpy(buf[0], s->d, sizeof buf[0]);
	s->r[0] = false;
	int i;
	for (i = 1; i < 4; i++) {
		memcpy(buf[i], buf[i - 1], sizeof buf[i]);
		rotate(&buf[i]);
		for (register size_t j = 0; j < i; j++) {
			if (shapeeq(&buf[i], &buf[j])) {
				s->r[i] = true;
				break;
			}
			s->r[i] = false;
		}
	}
	memcpy(buf[i], buf[0], sizeof buf[i]);
	flip(&buf[i]);
	for (register size_t j = 0; j < 4; j++) {
		if (shapeeq(&buf[4], &buf[j])) {
			s->r[4] = true;
			break;
		}
		s->r[4] = false;
	}
	for (i = 5; i < 8; i++) {
		memcpy(buf[i], buf[i - 1], sizeof buf[i]);
		rotate(&buf[i]);
		for (register size_t j = 0; j < i; j++) {
			if (shapeeq(&buf[i], &buf[j])) {
				s->r[i] = true;
				break;
			}
			s->r[i] = false;
		}
	}
}

static size_t
dfsmark(const struct tree t[const restrict static 1], const size_t x,
        const size_t y)
{
	spacetest_marked[y][x] = true;
	size_t a = 1u;
	if (x > 0 && !spacetest_marked[y][x - 1])
		a += dfsmark(t, x - 1, y);
	if (x + 1 < t->w && !spacetest_marked[y][x + 1])
		a += dfsmark(t, x + 1, y);
	if (y > 0 && !spacetest_marked[y - 1][x])
		a += dfsmark(t, x, y - 1);
	if (y + 1 < t->h && !spacetest_marked[y + 1][x])
		a += dfsmark(t, x, y + 1);
	return a;
}

static inline bool
spacetest(const struct tree t[const static 1], size_t n) [[reproducible]]
{
	assert(n < nshapes);
	assert(t->s[n] > 0);
	size_t required = 0u, actual = 0u, min_a = SIZE_MAX;
	for (; n < nshapes; n++) {
		actual += t->s[n] * shapes[n].a;
		if (shapes[n].a < min_a)
			min_a = shapes[n].a;
	}
	// Compute required area
	memcpy(spacetest_marked, space, sizeof space);
	for (register size_t y = 0; y < t->h; y++)
		for (register size_t x = 0; x < t->w; x++)
			if (!spacetest_marked[y][x]) {
				const size_t a = dfsmark(t, x, y);
				if (a >= min_a)
					actual += a;
			}
	return required <= actual;
}

static bool
backtrack(struct tree t[const restrict static 1],
          const struct btp p[const restrict static 1])
{
	if (p->n >= MAX_SHAPES)
		return true;
	if (!t->s[p->n]) {
		const struct btp param = {false, p->n + 1, 0, 0, 0};
		return backtrack(t, &param);
	}
	if (!spacetest(t, p->n))
		return false;
	t->s[p->n]--;
	bool s[3][3];
	memcpy(s, &shapes[p->n], sizeof s);
	int a;
	for (a = 0; a < p->a; a++) {
		rotate(&s);
		if (a == 4)
			flip(&s);
	}
	for (; a < (p->empty ? 4 : 8); a++) {
		if (shapes[p->n].r[a] || p->empty && a == 2)
			goto next;
		for (register size_t y = p->y; y + 3 <= t->h; y++)
			for (register size_t x = p->x; x + 3 <= t->w; x++)
				if (canfit(&s, x, y)) {
					setplaced(&s, x, y, true);
					const struct btp param =
						{false, p->n, x, y, a};
					if (backtrack(t, &param))
						return true;
					setplaced(&s, x, y, false);
				}
	next:
		rotate(&s);
		if (a == 4)
			flip(&s);
	}
	t->s[p->n]++;
	return false;
}

static inline bool
valid(struct tree t[const static 1]) [[reproducible]]
{
	// *vomits*
	if (t->w > 12) {
		unsigned acc = 0u;
		for (register size_t i = 0; i < nshapes; i++)
			acc += 9u * t->s[i];
		return acc <= t->w * t->h;
	} else {
		const struct btp param = {false, 0, 0, 0, 0};
		const bool r = backtrack(t, &param);
		memset(space, 0, sizeof space);
		return r;
	}
}

static inline bool
parse()
{
	unsigned x;
	int r;
	char c;
	while ((r = scanf("%u%c", &x, &c)) == 2) {
		switch (c) {
		default:
			fprintf(stderr, "Bad character: '%c'\n", c);
			return true;
		case ':':
			if (nshapes >= MAX_SHAPES) {
				fputs("Too many shapes.\n", stderr);
				return true;
			} else if (x != nshapes) {
				fputs("Wrong shape id.\n", stderr);
				return true;
			}
			for (register size_t y = 0; y < 3; y++)
				for (register size_t x = 0; x < 3; x++) {
					while ((r = fgetc(stdin)) == '\n');
					switch (r) {
					default:
						return true;
					case EOF:
						return true;
					case '#':
						shapes[nshapes].a++;
						[[fallthrough]];
					case '.':
						shapes[nshapes].d[y][x] =
							r == '#';
					}
				}
			// TODO: check shape is connected
			nshapes++;
			break;
		case 'x':
			if (ntrees >= MAX_TREES) {
				fputs("Too many trees.\n", stderr);
				return true;
			} else if (x > MAX_SPACE) {
				fputs("Tree area too big.\n", stderr);
				return true;
			}
			trees[ntrees].w = x;
			if (scanf("%u:", &x) < 1) {
				fputs("Input error.\n", stderr);
				return true;
			} else if (x > MAX_SPACE) {
				fputs("Tree area too big.\n", stderr);
				return true;
			}
			trees[ntrees].h = x;
			for (size_t i = 0; i < nshapes; i++) {
				if (scanf("%u", &x) < 1) {
					fputs("Input error.\n", stderr);
					return true;
				}
				trees[ntrees].s[i] = x;
			}
			ntrees++;
		}
	}
	if (ferror(stdin)) {
		fputs("Input error.\n", stderr);
		return true;
	}
	return false;
}

int
main()
{
	if (parse())
		return EXIT_FAILURE;
	for (register size_t i = 0; i < MAX_SHAPES; i++)
		markredundancies(&shapes[i]);
	unsigned count = 0;
	for (register size_t i = 0; i < ntrees; i++) {
		if (valid(&trees[i]))
			count++;
	}
	printf("%u\n", count);
}
