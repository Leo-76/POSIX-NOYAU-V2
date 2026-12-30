CC ?= cc
CFLAGS = -std=c11 -O1 -g -Wall -Wextra -Werror -Isrc -Iessais -fsanitize=address,undefined -fno-sanitize-recover
M = ordonnanceur pagination cache ffs mbuf terminal allocateur processus vnode lfs prise route memoire
essais: $(M:%=build/e_%)
	@r=0; for p in $^; do ./$$p || r=1; done; exit $$r
build/e_ffs: src/cache.c
build/e_%: essais/e_%.c src/%.c src/*.h essais/essai.h
	@mkdir -p build
	$(CC) $(CFLAGS) -o $@ $(filter %.c,$^)
clean:
	rm -rf build
.PHONY: essais clean
