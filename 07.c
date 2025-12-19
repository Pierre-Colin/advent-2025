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

constexpr size_t WIDTH = 192;

int
main()
{
	static unsigned long long timelines[WIDTH];
	static unsigned long long count[2] = { 0, 1 };
	static unsigned long long carry;
	static size_t x = 1;
	static bool wrap;
	register int c;
	while ((c = fgetc(stdin)) != EOF) {
		if (x >= WIDTH) {
			fputs("Input too wide.\n", stderr);
			return EXIT_FAILURE;
		}
		timelines[x] += carry;
		carry = 0ull;
		switch (c) {
		default:
			fprintf(stderr, "Unexpected character %c\n", (char) c);
			return EXIT_FAILURE;
		case '.':
			x++;
			break;
		case 'S':
			timelines[x++] = 1;
			break;
		case '^':
			if (!timelines[x]) {
				x++;
				break;
			}
			count[0]++;
			if (ckd_add(&count[1], count[1], carry = timelines[x]))
				wrap = true;
			timelines[x - 1] += carry;
			timelines[x++] = 0;
			break;
		case '\n':
			x = 1;
		}
	}
	if (ferror(stdin)) {
		fputs("Input error.\n", stderr);
		return EXIT_FAILURE;
	}
	printf("%llu\n%llu%s\n", count[0], count[1], wrap ? " (wrapped)" : "");
	if (count[0] != 1649ull || count[1] != 16937871060075ull)
		return EXIT_FAILURE;
}
