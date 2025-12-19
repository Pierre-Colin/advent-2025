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
#include <string.h>

constexpr size_t NUM_LIGHT = 10;

struct machine {
	size_t nl, nb;
	bool lght[NUM_LIGHT], btn[16][NUM_LIGHT];
	unsigned jlt[NUM_LIGHT];
};

static struct machine m;

[[nodiscard]]
static inline bool
getmachine(struct machine m[const restrict static 1])
{
	memset(m, 0, sizeof *m);
	register int r;
	while ((r = fgetc(stdin)) == ' ' || r == '\n' || r == '\t');
	if (r != '[')
		return false;
	{
		// Indicator lights
		char buf[17];
		if (scanf("%16[.#]", buf) < 1)
			return false;
		for (; buf[m->nl]; m->nl++)
			m->lght[m->nl] = buf[m->nl] == '#';
	}
	if (fgetc(stdin) != ']')
		return false;
	while ((r = fgetc(stdin)) == ' ' || r == '\n' || r == '\t');
	register size_t i = 0;
	while (r == '(') {
		if (m->nb >= 16)
			return false;
		unsigned x;
		while (scanf("%u,", &x) == 1) {
			if (x >= 16)
				return false;
			m->btn[m->nb][x] = true;
		}
		if (fgetc(stdin) != ')')
			return false;
		m->nb++;
		while ((r = fgetc(stdin)) == ' ' || r == '\n' || r == '\t');
	}
	if (r != '{')
		return false;
	i = 0;
	unsigned x;
	while (scanf("%u,", &x) == 1) {
		if (i >= m->nl)
			return false;
		m->jlt[i++] = x;
	}
	return fgetc(stdin) == '}';
}

[[nodiscard]]
static inline unsigned
optlights(const struct machine m) [[reproducible]]
{
	unsigned min = UINT_MAX, presses = 0u;
	bool on[16] = {false}, pressed[16] = {false};
	for (;;) {
		size_t i;
		for (i = 0; i < m.nb && pressed[i]; i++) {
			pressed[i] = false;
			presses--;
			for (size_t j = 0; j < m.nl; j++)
				on[j] ^= m.btn[i][j];
		}
		if (i >= m.nb)
			break;
		pressed[i] = true;
		presses++;
		for (size_t j = 0; j < m.nl; j++)
			on[j] ^= m.btn[i][j];
		bool match = true;
		for (i = 0; i < m.nl; i++)
			if (on[i] != m.lght[i]) {
				match = false;
				break;
			}
		if (match && presses < min)
			min = presses;
	}
	return min;
}

[[nodiscard]]
static unsigned
optjolts(const unsigned jlt[const static NUM_LIGHT]) [[reproducible]]
{
	const unsigned (* const pretty)[NUM_LIGHT] = (const unsigned (*)[NUM_LIGHT]) jlt;
	for (register size_t i = 0; i < m.nl; i++)
		if (jlt[i])
			goto recurse;
	return 0u;
recurse:
	unsigned min = UINT_MAX, presses = 0u, diff[NUM_LIGHT] = {};
	bool pressed[16] = {};
	for (;;) {
		unsigned lvl[NUM_LIGHT] = {};
		for (register size_t i = 0; i < m.nl; i++)
			if (diff[i] > jlt[i] || (lvl[i] = jlt[i] - diff[i]) % 2)
				goto increment;

		/* Reduce and recurse */ {
			for (register size_t i = 0; i < m.nl; i++)
				lvl[i] /= 2;
			const unsigned y = optjolts(lvl);
			if (y < UINT_MAX) {
				const unsigned m = presses + 2 * y;
				if (m < min)
					min = m;
			}
		}
	increment:
		size_t i;
		for (i = 0; i < m.nb && pressed[i]; i++) {
			pressed[i] = false;
			presses--;
			for (register size_t j = 0; j < m.nl; j++)
				if (m.btn[i][j])
					diff[j]--;
		}
		if (i >= m.nb)
			return min;
		pressed[i] = true;
		presses++;
		for (register size_t j = 0; j < m.nl; j++)
			if (m.btn[i][j])
				diff[j]++;
	}
}

int
main()
{
	static unsigned total[2];
	static bool wrap;
	while (getmachine(&m)) {
		total[0] += optlights(m);
		const unsigned p2 = optjolts(m.jlt);
		if (ckd_add(&total[1], total[1], p2))
			wrap = true;
	}
	if (ferror(stdin)) {
		fputs("Input error.\n", stderr);
		return EXIT_FAILURE;
	}
	printf("%u\n%u%s\n", total[0], total[1], wrap ? " (wrapped)" : "");
}
