/* Test access to the library: every defined symbol is renamed to p17_<name> so that each function
 * can be compared with the C library of the host. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define P(f) extern __typeof__(f) p17_##f;
#define PA(f, sym) extern __typeof__(f) p17_##f __asm__("p17_" sym);
static int checks, failures;
#define CHECK(c, ...) do { checks++; if (!(c)) { failures++; if (failures < 40) { \
    printf("FAIL %s:%d %s : ", __FILE__, __LINE__, #c); printf(__VA_ARGS__); putchar('\n'); } } } while (0)
#define DONE() do { printf("%s: %d checks, %d failures\n", __FILE__, checks, failures); return failures != 0; } while (0)
