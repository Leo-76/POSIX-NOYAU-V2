/* Bibliotheque des programmes : appels systeme et printf. Les chaines, qsort, etc. viennent
 * de import/px (FUNCTION-POSIX-24). */
#include "u.h"
#include <format.h>
int errno;
long appel(long n, long a, long b, long c)
{
    long r;
    __asm__ volatile("int $0x80" : "=a"(r) : "a"(n), "D"(a), "S"(b), "d"(c) : "memory");
    return r;
}
struct sortie { int fd, n; char d[256]; };
static void met(void *ctx, char c)
{
    struct sortie *s = ctx;
    s->d[s->n++] = c;
    if (s->n == sizeof s->d) { ecrit(s->fd, s->d, s->n); s->n = 0; }
}
static void vers(int fd, const char *f, va_list ap)
{
    struct sortie s; s.fd = fd; s.n = 0;
    formate(met, &s, f, ap);
    if (s.n) ecrit(fd, s.d, s.n);
}
void printf(const char *f, ...) { va_list ap; va_start(ap, f); vers(1, f, ap); va_end(ap); }
void fdprintf(int fd, const char *f, ...) { va_list ap; va_start(ap, f); vers(fd, f, ap); va_end(ap); }
