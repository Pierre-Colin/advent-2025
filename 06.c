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

struct result { unsigned long long sum, prod; };

constexpr size_t WIDTH = 4096;
constexpr size_t NUM_PROBLEM = 1024;

// Numbers read vertically.  Zero means the column has no number.
static unsigned long long vnum[WIDTH];

// Sum and product of numbers read horizontally.
static struct result hnum[NUM_PROBLEM];

// Totals and wraparound flags
static unsigned long long total[2];
static bool wrap[2];

static inline void
printresult(const size_t part)
{
	printf("%llu%s\n", total[part], wrap[part] ? " (wrapped)" : "");
}

int
main()
{
	size_t x = 0, p = 0;
	unsigned long long chnum = 0;
	for (;;) {
		int c = fgetc(stdin);
	main_cmp:
		if ('0' <= c && c <= '9') {
			if (x >= WIDTH) {
				fputs("Input too wide.\n", stderr);
				return EXIT_FAILURE;
			}
			do {
				vnum[x] = 10 * vnum[x] + c - '0';
				chnum = 10 * chnum + c - '0';
				x++;
				c = fgetc(stdin);
			} while ('0' <= c && c <= '9');
			if (p >= NUM_PROBLEM) {
				fputs("Too many problems.\n", stderr);
				return EXIT_FAILURE;
			}
			hnum[p].sum += chnum;
			if (hnum[p].prod == 0)
				hnum[p].prod = 1;
			hnum[p++].prod *= chnum;
			chnum = 0;
			x++;
			if (c == '\n')
				p = x = 0;
			if (c == EOF)
				break;
		} else if (c == '+') {
			if (ckd_add(&total[0], total[0], hnum[p].sum))
				wrap[0] = true;
			do {
				if (ckd_add(&total[1], total[1], vnum[x++]))
					wrap[1] = true;
				c = fgetc(stdin);
			} while (c == ' ');
			p++;
			goto main_cmp;
		} else if (c == '*') {
			if (ckd_add(&total[0], total[0], hnum[p].prod))
				wrap[0] = true;
			unsigned long long ctot = 1;
			do {
				if (vnum[x] && ckd_mul(&ctot, ctot, vnum[x]))
					wrap[1] = true;
				x++;
				c = fgetc(stdin);
			} while (c == ' ');
			if (ckd_add(&total[1], total[1], ctot))
				wrap[1] = true;
			p++;
			goto main_cmp;
		} else if (c == ' ') {
			x++;
		} else if (c == '\n') {
			x = p = 0;
		} else if (c == EOF) {
			break;
		} else {
			fprintf(stderr, "Invalid character: '%c'.\n", c);
			return EXIT_FAILURE;
		}
	}
	printresult(0);
	printresult(1);
}
