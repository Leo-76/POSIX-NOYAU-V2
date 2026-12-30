#!/bin/sh
# tests/one.sh NAME: build and run a single library test (tests/test_NAME.c).
set -e
cd "$(dirname "$0")/.."
make -s build/libposix17.a
mkdir -p build/test
nm --defined-only build/libposix17.a | awk 'NF==3 && $2 ~ /^[TDBRWVC]$/ {print $3, "p17_" $3}' | sort -u > build/test/syms
objcopy --redefine-syms=build/test/syms build/libposix17.a build/test/libp17.a
${CC:-gcc} -std=gnu11 -O0 -g -fno-builtin -frounding-math -w "tests/test_$1.c" build/test/libp17.a -o "build/test/test_$1" -lm -lpthread $(ls /usr/lib/x86_64-linux-gnu/libcrypt.so >/dev/null 2>&1 && echo -lcrypt)
"build/test/test_$1"
