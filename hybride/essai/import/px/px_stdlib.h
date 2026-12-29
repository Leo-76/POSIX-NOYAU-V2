/* <stdlib.h>; every function is prefixed with px_. setkey() is not provided. */
#ifndef PX_STDLIB_H
#define PX_STDLIB_H

#include <stddef.h>
#include <stdlib.h>

_Noreturn void px__Exit(int status);
long px_a64l(const char *s);
_Noreturn void px_abort(void);
int px_abs(int v);
void *px_aligned_alloc(size_t align, size_t size);
int px_at_quick_exit(void (*fn)(void));
int px_atexit(void (*fn)(void));
double px_atof(const char *s);
int px_atoi(const char *s);
long px_atol(const char *s);
long long px_atoll(const char *s);
void *px_bsearch(const void *key, const void *base, size_t n, size_t size, int (*cmp)(const void *, const void *));
void *px_calloc(size_t n, size_t size);
div_t px_div(int num, int den);
double px_drand48(void);
double px_erand48(unsigned short x[3]);
_Noreturn void px_exit(int status);
void px_free(void *p);
char *px_getenv(const char *name);
int px_getsubopt(char **restrict option, char *const *restrict tokens, char **restrict value);
int px_grantpt(int fd);
char *px_initstate(unsigned seed, char *state, size_t size);
long px_jrand48(unsigned short x[3]);
char *px_l64a(long value);
long px_labs(long v);
void px_lcong48(unsigned short p[7]);
ldiv_t px_ldiv(long num, long den);
long long px_llabs(long long v);
lldiv_t px_lldiv(long long num, long long den);
long px_lrand48(void);
void *px_malloc(size_t size);
int px_mblen(const char *s, size_t n);
size_t px_mbstowcs(wchar_t *restrict dst, const char *restrict src, size_t n);
int px_mbtowc(wchar_t *restrict out, const char *restrict s, size_t n);
char *px_mkdtemp(char *tmpl);
int px_mkostemp(char *tmpl, int flags);
int px_mkstemp(char *tmpl);
long px_mrand48(void);
long px_nrand48(unsigned short x[3]);
int px_posix_memalign(void **out, size_t align, size_t size);
int px_posix_openpt(int flags);
char *px_ptsname(int fd);
int px_ptsname_r(int fd, char *buf, size_t size);
int px_putenv(char *string);
void px_qsort(void *base, size_t n, size_t size, int (*cmp)(const void *, const void *));
void px_qsort_r(void *base, size_t n, size_t size, int (*cmp)(const void *, const void *, void *), void *arg);
_Noreturn void px_quick_exit(int status);
int px_rand(void);
long px_random(void);
void *px_realloc(void *p, size_t size);
void *px_reallocarray(void *p, size_t n, size_t size);
char *px_realpath(const char *restrict path, char *restrict out);
char *px_secure_getenv(const char *name);
unsigned short *px_seed48(unsigned short seed[3]);
int px_setenv(const char *name, const char *value, int overwrite);
char *px_setstate(char *state);
void px_srand(unsigned seed);
void px_srand48(long seed);
void px_srandom(unsigned seed);
double px_strtod(const char *restrict s, char **restrict end);
float px_strtof(const char *restrict s, char **restrict end);
long px_strtol(const char *restrict s, char **restrict endp, int base);
long double px_strtold(const char *restrict s, char **restrict end);
long long px_strtoll(const char *restrict s, char **restrict endp, int base);
unsigned long px_strtoul(const char *restrict s, char **restrict endp, int base);
unsigned long long px_strtoull(const char *restrict s, char **restrict endp, int base);
int px_system(const char *command);
int px_unlockpt(int fd);
int px_unsetenv(const char *name);
size_t px_wcstombs(char *restrict dst, const wchar_t *restrict src, size_t n);
int px_wctomb(char *s, wchar_t wc);

int px_rand_r(unsigned *seed);

#endif
