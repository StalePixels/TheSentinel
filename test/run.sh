#!/bin/sh
# The tests that run on a computer: the original's own code against the new rules, and
# the view in the NEX against the same view in C. See test/README.md.
#   test/run.sh [landscapes]
set -e
cd "$(dirname "$0")/.."
: "${Z80_CORE:?the folder of github.com/superzazu/z80, with z80.c and z80.h}"
DISK="original/The Sentinel.dsk"
[ -f "$DISK" ] || { echo "$DISK is missing" >&2; exit 1; }
LANDS=${1:-60}
BUILD=${TS_BUILD:-release}
OUT=build/test
mkdir -p $OUT
CC="${CC:-cc} -O2 -fno-common -DHOST -Wall -Wextra -Isrc -Itest/rules -Itest/view -I$Z80_CORE"
RULES="src/rules/objects.c src/rules/land.c src/rules/ray.c src/rules/enemy.c src/rules/act.c src/rules/state.c src/view/arc.c src/view/tables.c"
VIEW="src/shared.c src/view/view.c src/view/model.c src/view/fast_c.c src/view/colours.c"
${CC%% *} -O2 -fno-common -w -c "$Z80_CORE/z80.c" -o $OUT/z80.o
$CC test/rules/compare.c test/rules/original.c $RULES $OUT/z80.o -o $OUT/rules &
$CC test/view/compare.c test/view/next.c test/rules/original.c $RULES $VIEW $OUT/z80.o -o $OUT/view &
$CC test/next/solve.c test/rules/original.c $RULES $OUT/z80.o -o $OUT/solve &
wait
for job in 1 2 3 4; do
    timeout 55 $OUT/rules "$DISK" "$LANDS" 2000 $job > $OUT/rules.$job 2>&1 &
done
for job in 1 2; do
    timeout 55 $OUT/view "$DISK" build/$BUILD/TheSentinel.nex build/$BUILD/tmp/TheSentinel.map 30 $job > $OUT/view.$job 2>&1 &
done
wait
bad=0
for f in $OUT/rules.[1-4]; do tail -n 1 $f; tail -n 1 $f | grep -q 'the same$' || bad=1; done
for f in $OUT/view.[12]; do grep landscapes: $f || bad=1; grep -q 'the same$' $f || bad=1; done
exit $bad
