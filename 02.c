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

/* TODO: make it more resilient to allocation failure */

constexpr size_t SIZE = 20000;

enum mark_result { M_ERROR = -1, M_NEW, M_REMEMBER };

static unsigned long total[2];
static unsigned long * restrict mem;
static size_t nmem;
static bool error;

[[nodiscard]]
static inline unsigned
ndigits(unsigned long id) [[unsequenced]]
{
	register unsigned acc = 0;
	while (id) {
		id /= 10;
		acc++;
	}
	return acc;
}

[[nodiscard]]
static inline unsigned long
pow10(unsigned n) [[unsequenced]]
{
	register unsigned long acc = 1;
	while (n--)
		acc *= 10;
	return acc;
}

[[nodiscard]]
static inline unsigned long
getshift(unsigned long n)
{
	register unsigned long acc = 1;
	while (n) {
		n /= 10;
		acc *= 10;
	}
	return acc;
}

[[nodiscard]]
static inline unsigned long
getlimit(const unsigned long max) [[unsequenced]]
{
	// Smallest power of 10 greater than max
	const div_t d = div(ndigits(max), 2);
	return pow10(d.quot + d.rem);
}

static enum mark_result
mark(const unsigned long id)
{
	// Binary search
	register size_t lo = 0, hi = nmem;
	while (lo < hi) {
		const size_t mid = lo + (hi - lo) / 2;
		if (mem[mid] < id)
			lo = mid + 1;
		else if (mem[mid] > id)
			hi = mid;
		else
			return M_REMEMBER;
	}
	if (nmem && mem[lo] == id)
		return M_REMEMBER;
	if (nmem >= SIZE)
		return M_ERROR;
	memmove(&mem[lo + 1], &mem[lo], sizeof (unsigned long[nmem++ - lo]));
	mem[lo] = id;
	return M_NEW;
}

static inline void
procrange(const unsigned long min, const unsigned long max)
{
	nmem = 0;
	const unsigned long lim = getlimit(max);
	for (unsigned long x = 1; x < lim; x++) {
		const unsigned long shift = getshift(x);
		unsigned long y = x;
		unsigned c = 1;
		do {
			y = shift * y + x;
			c++;
		} while (y < min);
		while (y <= max) {
			switch (mark(y)) {
			case M_ERROR:
				error = true;
				break;
			case M_NEW:
				if (ckd_add(&total[1], total[1], y))
					error = true;
			}
			if (c++ == 2)
				total[0] += y;
			y = shift * y + x;
		}
	}
}

int main()
{
	if (!(mem = malloc(sizeof (unsigned long[SIZE])))) {
		puts("Error\nError");
		return EXIT_FAILURE;
	}
	unsigned long min, max;
	int r;
	while ((r = scanf(" %lu-%lu,", &min, &max)) != EOF) {
		if (r != 2 || min > max) {
			fputs("Input format error.\n", stderr);
			free(mem);
			return EXIT_FAILURE;
		}
		procrange(min, max);
	}
	free(mem);
	if (ferror(stdin)) {
		fputs("Input error.\n", stderr);
		return EXIT_FAILURE;
	}
	if (error)
		printf("%lu\nError\n", total[0]);
	else
		printf("%lu\n%lu\n", total[0], total[1]);
}
