#include <stdckdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

[[nodiscard]]
static inline unsigned long
sum(const size_t n, const char m[const static n]) [[reproducible]]
{
	register unsigned long acc = 0;
	for (register size_t i = 0; i < n; i++)
		acc = 10 * acc + m[i];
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
			total[0] += sum(2, &mem[0]);
			if (ckd_add(&total[1], total[1], sum(12, &mem[2])))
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
		total[0] += sum(2, &mem[0]);
		if (ckd_add(&total[1], total[1], sum(12, &mem[2])))
			wrap = true;
	}
	printf("%lu\n%lu%s\n", total[0], total[1], wrap ? " (wrapped)" : "");
}
