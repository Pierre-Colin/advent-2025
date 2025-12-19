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
#include <stdckdint.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

constexpr size_t NUM_OUT = 20;
constexpr size_t NUM_DEV = 640;

struct vertex { size_t n, out[NUM_OUT]; };

static struct vertex vertices[NUM_DEV];
static size_t nvert;
static unsigned long long paths[NUM_DEV][NUM_DEV];
static char mark[NUM_DEV];

static inline size_t
getdev(const char name[const static 4]) [[reproducible]]
{
	struct assoc { char name[4]; size_t id; };
	static struct assoc lookup[NUM_DEV];
	size_t lo = 0, hi = nvert;
	while (lo < hi) {
		const size_t mid = lo + (hi - lo) / 2;
		const int cmp = strcmp(name, lookup[mid].name);
		if (!cmp)
			return lookup[mid].id;
		if (cmp < 0)
			hi = mid;
		else
			lo = mid + 1;
	}
	if (nvert >= NUM_DEV)
		return SIZE_MAX;
	memmove(&lookup[lo + 1], &lookup[lo], sizeof (struct assoc[nvert - lo]));
	memcpy(lookup[lo].name, name, 4);
	return lookup[lo].id = nvert++;
}

static bool
dfs(const size_t i)
{
	switch (mark[i]) {
	case 0: mark[i] = 1; break;
	case 1:
		fputs("Cycle detected.\n", stderr);
		return true;
	case 2: return false;
	default: unreachable();
	}
	paths[i][i] = 1u;
	for (register size_t j = 0; j < vertices[i].n; j++) {
		if (dfs(vertices[i].out[j]))
			return true;
		for (register size_t k = 0; k < nvert; k++)
			if (ckd_add(&paths[i][k], paths[i][k],
			            paths[vertices[i].out[j]][k])) {
				fputs("Too many paths.\n", stderr);
				return true;
			}
	}
	mark[i] = 2;
	return false;
}

static inline bool
finalize()
{
	for (register size_t i = 0; i < nvert; i++)
		if (!mark[i] && dfs(i))
			return true;
	return false;
}

static inline unsigned long long
numpathsyou() [[unsequenced]]
{
	const size_t you = getdev("you"), out = getdev("out");
	return you >= SIZE_MAX || out >= SIZE_MAX ? 0u : paths[you][out];
}

static inline unsigned long long
numpathssvr() [[unsequenced]]
{
	const size_t svr = getdev("svr"), dac = getdev("dac"),
	             fft = getdev("fft"), out = getdev("out");
	if (svr >= SIZE_MAX || dac >= SIZE_MAX || fft >= SIZE_MAX
	    || out >= SIZE_MAX || !paths[dac][fft] && !paths[fft][dac])
		return 0u;
	if (paths[dac][fft])
		return paths[svr][dac] * paths[dac][fft] * paths[fft][out];
	else
		return paths[svr][fft] * paths[fft][dac] * paths[dac][out];
}

int
main()
{
	/* Parsing */ {
		static size_t cur = SIZE_MAX;
		char buf[4], op;
		int r;
		while ((r = scanf(" %3[a-z]%c", buf, &op)) >= 1) {
			const size_t id = getdev(buf);
			if (id >= SIZE_MAX) {
				fputs("Too many devices.\n", stderr);
				return EXIT_FAILURE;
			}
			if (r == 1 || op == ' ' || op == '\n') {
				if (cur >= SIZE_MAX) {
					fputs("Bad input format.\n", stderr);
					return EXIT_FAILURE;
				} else if (vertices[cur].n >= NUM_OUT) {
					fputs("Children overflow.\n", stderr);
					return EXIT_FAILURE;
				}
				vertices[cur].out[vertices[cur].n++] = id;
			} else if (op == ':') {
				cur = id;
			} else {
				fprintf(stderr, "Bad character: '%c'\n", op);
				return EXIT_FAILURE;
			}
		}
	}
	if (ferror(stdin)) {
		fputs("Puzzle input error.\n", stderr);
		return EXIT_FAILURE;
	}
	if (finalize())
		return EXIT_FAILURE;
	printf("%llu\n%llu\n", numpathsyou(), numpathssvr());
}
