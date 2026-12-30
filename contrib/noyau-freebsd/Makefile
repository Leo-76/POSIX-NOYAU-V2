CC ?= cc
CFLAGS = -std=c11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -Isrc -Itests
TESTS = $(patsubst tests/test_%.c,build/%,$(wildcard tests/test_*.c))
check: $(TESTS)
	@for t in $(TESTS); do $$t || exit 1; echo "ok $$t"; done
build/%: tests/test_%.c src/%.c src/%.h tests/t.h
	@mkdir -p build
	$(CC) $(CFLAGS) tests/test_$*.c src/$*.c $(EXTRA_$*) -o $@
clean:
	rm -rf build
EXTRA_tcpconn = src/tcp.c src/ip.c
build/tcpconn: $(EXTRA_tcpconn) src/tcp.h src/ip.h
