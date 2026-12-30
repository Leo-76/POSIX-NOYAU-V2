CC ?= cc
CFLAGS ?= -O2 -g
CFLAGS += -std=gnu11 -Wall -Wextra -Iinclude
OBJ := $(patsubst %.c,%.o,$(wildcard src/*.c))

all: libpile.a pile
src/%.o: src/%.c include/pile.h src/interne.h
	$(CC) $(CFLAGS) -c $< -o $@
libpile.a: $(OBJ)
	$(AR) rcs $@ $^
pile: app/pile.c libpile.a
	$(CC) $(CFLAGS) $< libpile.a -o $@
tests/essais: tests/essais.c libpile.a
	$(CC) $(CFLAGS) $< libpile.a -o $@

test: tests/essais
	./tests/essais
# memes essais avec les verificateurs d'adresses et de comportements indefinis
verif:
	$(CC) $(CFLAGS) -fsanitize=address,undefined -fno-sanitize-recover=all tests/essais.c src/*.c -o tests/essais-verif
	./tests/essais-verif
clean:
	rm -f $(OBJ) libpile.a pile tests/essais tests/essais-verif
.PHONY: all test verif clean
