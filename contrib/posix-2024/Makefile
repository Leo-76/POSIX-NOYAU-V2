CC ?= cc
CFLAGS ?= -std=gnu17 -O2 -Wall -Wextra -fno-builtin -frounding-math
CPPFLAGS += -D_GNU_SOURCE -Iinclude
LDLIBS = -lm -pthread
SRC := $(wildcard src/*/*.c)
OBJ := $(SRC:.c=.o)

all: libpx.a

libpx.a: $(OBJ)
	$(AR) rcs $@ $^

$(OBJ): $(wildcard include/*.h src/stdlib/*.h)

TESTS := $(patsubst %.c,%,$(wildcard tests/*.c))

test: $(TESTS)
	for t in $(TESTS); do ./$$t || exit 1; done

tests/%: tests/%.c libpx.a
	$(CC) $(CPPFLAGS) $(CFLAGS) $< libpx.a $(LDLIBS) -o $@

clean:
	$(RM) $(OBJ) libpx.a $(patsubst %.c,%,$(wildcard tests/*.c))

.PHONY: all test clean
