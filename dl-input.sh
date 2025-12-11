if [ $# -lt 1 ]
then
	echo Usage: $0 C
	echo
	echo C is your AoC authentication cookie.
	exit 1
fi

OPTS="-Z"
for d in {1..12}
do
	OPTS += " -o input-$d https://adventofcode.com/2025/day/$d/input"
done
curl "--cookie=$1" $OPTS
