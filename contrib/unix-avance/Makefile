CC      ?= gcc
CFLAGS  = -std=gnu11 -O2 -g -Wall -Wextra -Wno-unused-parameter -Wno-clobbered -Iinclude -Idb -pthread
LDLIBS  = -pthread -lrt
LIB     = build/libapue.a
LIBOBJ  = $(patsubst lib/%.c,build/lib/%.o,$(wildcard lib/*.c)) build/db/db.o
PROGS   = $(patsubst %.c,bin/%,$(notdir $(wildcard ch*/*.c server/*.c pty/*.c print/*.c db/t_*.c exercises/*/*.c)))
VPATH   = $(sort $(dir $(wildcard ch*/*.c exercises/*/*.c))) server pty print db

all: $(LIB) $(PROGS)

build/%.o: %.c include/apue.h
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c -o $@ $<

build/lib/%.o: lib/%.c include/apue.h
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c -o $@ $<

$(LIB): $(LIBOBJ)
	$(AR) rcs $@ $^

bin/%: %.c $(LIB) include/apue.h
	@mkdir -p bin
	$(CC) $(CFLAGS) -o $@ $< $(LIB) $(LDLIBS)

check: all
	sh tests/run.sh

clean:
	rm -rf build bin

.PHONY: all check clean
