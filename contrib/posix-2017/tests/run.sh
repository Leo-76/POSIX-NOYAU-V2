#!/bin/sh
# Rename every symbol of the library to p17_<name>, then compare it with the host C library.
set -e
cd "$(dirname "$0")/.."
make -s build/libposix17.a
mkdir -p build/test
nm --defined-only build/libposix17.a | awk 'NF==3 && $2 ~ /^[TDBRWVC]$/ {print $3, "p17_" $3}' | sort -u > build/test/syms
objcopy --redefine-syms=build/test/syms build/libposix17.a build/test/libp17.a
rc=0
for t in tests/test_*.c; do
    n=$(basename "$t" .c)
    ${CC:-gcc} -std=gnu11 -O0 -g -fno-builtin -frounding-math -w "$t" build/test/libp17.a -o "build/test/$n" -lm -lpthread -lcrypt
    "build/test/$n" || rc=1
done
if [ -x tests/utils.sh ]; then tests/utils.sh || rc=1; fi
if [ -x bin/sh ]; then tests/sh.sh || rc=1; fi
if [ -x bin/awk ]; then tests/awk.sh || rc=1; fi
if [ -x bin/make ]; then tests/tools.sh || rc=1; fi
if [ -x bin/sccs ]; then tests/sccs.sh || rc=1; fi
exit $rc
