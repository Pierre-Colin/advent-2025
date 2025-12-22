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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Updates the state m with size N and capacity C by accounting for joltage J.
static inline bool
push(const char j, const size_t n, const size_t c, char m[const static c])
{
	if (n < c) {
		m[n] = j;
		return true;
	}
	const size_t last = c - 1;
	for (register size_t i = 0; i + 1 < c; i++) {
		if (m[i] < m[i + 1]) {
			memmove(&m[i], &m[i + 1], last - i);
			m[last] = j;
			return false;
		}
	}
	if (m[last] < j)
		m[last] = j;
	return false;
}

// Computes largest joltage from final state
[[nodiscard]]
static inline unsigned long
mkjolt(size_t n, const char m[static n]) [[reproducible]]
{
	register unsigned long acc = 0;
	for (; n; n--)
		acc = 10 * acc + *m++;
	return acc;
}

int
main()
{
	static char mem[14];
	static size_t p1n, p2n;
	static unsigned long total[2];
	static bool wrap;
	int r;
	while ((r = fgetc(stdin)) != EOF) {
		if ('1' <= r && r <= '9') {
			const char b = r - '0';
			if (push(b, p1n, 2, &mem[0]))
				p1n++;
			if (push(b, p2n, 12, &mem[2]))
				p2n++;
		} else if (r == '\n' && p2n >= 12) {
			total[0] += mkjolt(2, &mem[0]);
			if (ckd_add(&total[1], total[1], mkjolt(12, &mem[2])))
				wrap = true;
			p1n = p2n = 0;
		} else {
			fputs("Input format error.\n", stderr);
			return EXIT_FAILURE;
		}
	}
	if (ferror(stdin)) {
		fputs("Input error.\n", stderr);
		return EXIT_FAILURE;
	}
	if (p1n) {
		total[0] += mkjolt(2, &mem[0]);
		if (ckd_add(&total[1], total[1], mkjolt(12, &mem[2])))
			wrap = true;
	}
	printf("%lu\n%lu%s\n", total[0], total[1], wrap ? " (wrapped)" : "");
}
