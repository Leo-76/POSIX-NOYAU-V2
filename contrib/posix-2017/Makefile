CC ?= gcc
CFLAGS ?= -O2 -g
# -fno-builtin: the compiler must not replace our loops with calls to the very functions they implement.
LIBFLAGS = -std=gnu11 -fno-builtin -fno-tree-loop-distribute-patterns -frounding-math -fno-stack-protector -fno-delete-null-pointer-checks -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=0

SRC := $(wildcard src/*.c) $(wildcard src/*.S)
OBJ := $(patsubst src/%,build/%.o,$(SRC))
LIB := build/libposix17.a
UTILS := $(patsubst utils/%.c,bin/%,$(wildcard utils/*.c)) bin/sh

all: $(LIB) $(UTILS)

build/%.o: src/% Makefile
	@mkdir -p build
	$(CC) $(CFLAGS) $(LIBFLAGS) -Wall -c $< -o $@

$(LIB): $(OBJ)
	$(AR) rcs $@ $^

bin/%: utils/%.c utils/common.h
	@mkdir -p bin
	$(CC) $(CFLAGS) -std=gnu11 -Wall $< -o $@ -lm

bin/sh: $(wildcard utils/sh/*.c) utils/sh/sh.h utils/common.h
	@mkdir -p bin
	$(CC) $(CFLAGS) -std=gnu11 -Wall $(filter %.c,$^) -o $@

check: all
	tests/run.sh

clean:
	rm -rf build bin
.PHONY: all check clean

# cancellation unwinds through pthread_cond_wait, which has to take the mutex back
build/sync.c.o: CFLAGS += -fexceptions
