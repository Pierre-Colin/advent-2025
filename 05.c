#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct range { unsigned long long min, max; };

constexpr size_t SIZE = 256;

static struct range ranges[SIZE];
static size_t nr;

static inline void
push(const struct range r[const restrict static 1])
{
	register size_t lo = 0, hi = nr;
	while (lo < hi) {
		const size_t mid = lo + (hi - lo) / 2;
		if (ranges[mid].min < r->min)
			lo = mid + 1;
		else
			hi = mid;
	}
	memmove(&ranges[lo + 1],
	        &ranges[lo],
	        sizeof (struct range[++nr - lo]));
	ranges[lo] = *r;
	register bool found;
	do {
		found = false;
		for (lo = 0; lo + 1 < nr; lo++)
			if (ranges[lo].max + 1 >= ranges[lo + 1].min) {
				if (ranges[lo].max < ranges[lo + 1].max)
					ranges[lo].max = ranges[lo + 1].max;
				memmove(&ranges[lo + 1],
					&ranges[lo + 2],
					sizeof (struct range[--nr - lo - 1]));
				found = true;
			}
	} while (found);
}

static inline bool
fresh(const unsigned long long id)
{
	for (register size_t r = 0; r < nr; r++)
		if (ranges[r].min <= id && id <= ranges[r].max)
			return true;
	return false;
}

[[nodiscard]]
static inline unsigned long long
countall()
{
	static unsigned long long count;
	const struct range * const end = &ranges[nr];
	for (register const struct range *it = ranges; it < end; it++)
		count += it->max - it->min + 1;
	return count;
}

int
main()
{
	struct range in;
	int r;
	while ((r = scanf("%llu-%llu", &in.min, &in.max)) == 2) {
		if (nr >= SIZE) {
			fputs("Too many ranges.\n", stderr);
			return EXIT_FAILURE;
		}
		push(&in);
	}
	if (r != 1)
		goto fail;
	register size_t count = fresh(in.min);
	while ((r = scanf("%llu", &in.min)) != EOF)
		if (fresh(in.min))
			count++;
	if (ferror(stdin))
		goto fail;
	printf("%zu\n%llu\n", count, countall());
	return EXIT_SUCCESS;
fail:
	fputs("Input error.\n", stderr);
	return EXIT_FAILURE;
}
