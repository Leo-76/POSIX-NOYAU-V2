/* Differential tests: each px_ function is compared with the system libc (C locale). */
#include "px_ctype.h"
#include "px_stdlib.h"
#include "px_string.h"
#include "px_strings.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

static long checks, failures;

#define CHECK(cond) do { \
    checks++; \
    if (!(cond) && failures++ < 20) \
        printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
} while (0)

static int sign(int v) { return (v > 0) - (v < 0); }

static void random_string(char *s, int max)
{
    static const char set[] = "aAbBcC ,;x0\t\200\377";
    int n = rand() % max;

    for (int i = 0; i < n; i++)
        s[i] = set[rand() % (sizeof set - 1)];
    s[n] = '\0';
}

#define SAME_PTR(mine, theirs, a, b) do { \
    const char *m_ = (mine), *t_ = (theirs); \
    CHECK((m_ == NULL) == (t_ == NULL) && (m_ == NULL || m_ - (a) == t_ - (b))); \
} while (0)

static void test_string(void)
{
    for (int it = 0; it < 20000; it++) {
        char a[64], b[64], x[160], y[160];
        size_t n = (size_t)(rand() % 40);
        int c = rand() % 2 ? "abc ,\0"[rand() % 6] : rand() % 256;

        random_string(a, 40);
        random_string(b, rand() % 2 ? 4 : 40);

        CHECK(px_strlen(a) == strlen(a));
        CHECK(px_strnlen(a, n) == strnlen(a, n));
        CHECK(sign(px_strcmp(a, b)) == sign(strcmp(a, b)));
        CHECK(sign(px_strncmp(a, b, n)) == sign(strncmp(a, b, n)));
        CHECK(sign(px_memcmp(a, b, n)) == sign(memcmp(a, b, n)));
        CHECK(sign(px_strcoll(a, b)) == sign(strcoll(a, b)));
        CHECK(sign(px_strcasecmp(a, b)) == sign(strcasecmp(a, b)));
        CHECK(sign(px_strncasecmp(a, b, n)) == sign(strncasecmp(a, b, n)));
        SAME_PTR(px_strchr(a, c), strchr(a, c), a, a);
        SAME_PTR(px_strrchr(a, c), strrchr(a, c), a, a);
        SAME_PTR(px_memchr(a, c, n), memchr(a, c, n), a, a);
        SAME_PTR(px_strstr(a, b), strstr(a, b), a, a);
        SAME_PTR(px_memmem(a, n, b, strlen(b)), memmem(a, n, b, strlen(b)), a, a);
        SAME_PTR(px_strpbrk(a, b), strpbrk(a, b), a, a);
        CHECK(px_strspn(a, b) == strspn(a, b));
        CHECK(px_strcspn(a, b) == strcspn(a, b));

        /* writers: fill both buffers identically, then compare them entirely */
#define BOTH(mine, theirs) do { \
    memset(x, '#', sizeof x); memset(y, '#', sizeof y); \
    strcpy(x, b); strcpy(y, b); \
    mine; theirs; \
    CHECK(memcmp(x, y, sizeof x) == 0); \
} while (0)
        BOTH(px_strcpy(x, a), strcpy(y, a));
        BOTH(px_stpcpy(x, a), stpcpy(y, a));
        BOTH(px_strncpy(x, a, n), strncpy(y, a, n));
        BOTH(px_stpncpy(x, a, n), stpncpy(y, a, n));
        BOTH(px_strcat(x, a), strcat(y, a));
        BOTH(px_strncat(x, a, n), strncat(y, a, n));
        BOTH(CHECK(px_strlcpy(x, a, n) == strlen(a)), strlcpy(y, a, n));
        BOTH(px_strlcat(x, a, n), strlcat(y, a, n));
        BOTH(px_memcpy(x, a, n), memcpy(y, a, n));
        BOTH(px_memset(x, c, n), memset(y, c, n));
        BOTH(px_memccpy(x, a, c, n), memccpy(y, a, c, n));
        BOTH(px_strxfrm(x, a, n), if (strlen(a) < n) strxfrm(y, a, n));
        size_t from = (size_t)(rand() % 20), to = (size_t)(rand() % 20);
        BOTH(px_memmove(x + to, x + from, n), memmove(y + to, y + from, n));

        char *s1 = px_strdup(a), *s2 = px_strndup(a, n), *s3 = strndup(a, n);
        CHECK(s1 && strcmp(s1, a) == 0);
        CHECK(s2 && s3 && strcmp(s2, s3) == 0);
        free(s1); free(s2); free(s3);

        char *save1, *save2;
        strcpy(x, a); strcpy(y, a);
        char *p = px_strtok_r(x, b, &save1), *q = strtok_r(y, b, &save2);
        while (p && q) {
            CHECK(p - x == q - y && strcmp(p, q) == 0);
            p = px_strtok_r(NULL, b, &save1);
            q = strtok_r(NULL, b, &save2);
        }
        CHECK(p == NULL && q == NULL);
    }

    char words[] = " one two ";
    CHECK(strcmp(px_strtok(words, " "), "one") == 0);
    CHECK(strcmp(px_strtok(NULL, " "), "two") == 0);
    CHECK(px_strtok(NULL, " ") == NULL);

    char buf[64];
    CHECK(strcmp(px_strerror(ENOENT), "No such file or directory") == 0);
    CHECK(px_strerror_r(EINVAL, buf, sizeof buf) == 0);
    CHECK(px_strerror_r(EINVAL, buf, 3) == ERANGE);
    CHECK(px_strerror_r(-1, buf, sizeof buf) == EINVAL);
    CHECK(strstr(px_strerror(9999), "9999") != NULL);
    CHECK(strcmp(px_strsignal(2), "Interrupt") == 0);
}

static void test_ctype(void)
{
#define CLASS(f) CHECK(!px_##f(c) == !f(c)); CHECK(!px_##f##_l(c, 0) == !f(c))
    for (int c = -1; c < 256; c++) {
        CLASS(isalnum); CLASS(isalpha); CLASS(isblank); CLASS(iscntrl);
        CLASS(isdigit); CLASS(isgraph); CLASS(islower); CLASS(isprint);
        CLASS(ispunct); CLASS(isspace); CLASS(isupper); CLASS(isxdigit);
        CHECK(px_tolower(c) == tolower(c));
        CHECK(px_toupper(c) == toupper(c));
    }
}

#define SAME_CONVERSION(f, s, base) do { \
    char *e1 = NULL, *e2 = NULL; \
    errno = 0; __typeof__(f(s, &e1, base)) v1 = px_##f(s, &e1, base); int r1 = errno; \
    errno = 0; __typeof__(v1) v2 = f(s, &e2, base); int r2 = errno; \
    CHECK(v1 == v2 && r1 == r2); \
    if (r1 != EINVAL) CHECK(e1 == e2); /* end is unspecified for a bad base */ \
} while (0)

static int by_value(const void *a, const void *b)
{
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

static void test_stdlib(void)
{
    static const char *const edge[] = {
        "", " ", "-", "+", "0", "-0", "0x", "0X1g", "08", "  -12abc", "+0x1F", "zz",
        "2147483647", "-2147483648", "9223372036854775807", "9223372036854775808",
        "-9223372036854775808", "-9223372036854775809", "18446744073709551615",
        "18446744073709551616", "-1", "-18446744073709551615", "99999999999999999999999",
    };
    static const int bases[] = {0, 2, 8, 10, 16, 36, 1, 37};

    for (size_t i = 0; i < sizeof edge / sizeof *edge; i++)
        for (size_t j = 0; j < sizeof bases / sizeof *bases; j++) {
            SAME_CONVERSION(strtol, edge[i], bases[j]);
            SAME_CONVERSION(strtoll, edge[i], bases[j]);
            SAME_CONVERSION(strtoul, edge[i], bases[j]);
            SAME_CONVERSION(strtoull, edge[i], bases[j]);
        }
    CHECK(px_atoi(" -42x") == -42);
    CHECK(px_atol("123456") == 123456L);
    CHECK(px_atoll("-9000000000") == -9000000000LL);
    CHECK(px_abs(-3) == 3 && px_labs(-4L) == 4 && px_llabs(-5LL) == 5);
    CHECK(px_div(-7, 2).quot == -3 && px_div(-7, 2).rem == -1);
    CHECK(px_ldiv(7, -2).quot == -3 && px_lldiv(7, -2).rem == 1);
    CHECK(px_ffs(0) == 0 && px_ffs(8) == 4 && px_ffs(INT_MIN) == 32);
    CHECK(px_ffsl(LONG_MIN) == (int)(sizeof(long) * CHAR_BIT));
    CHECK(px_ffsll(12) == 3);

    for (int it = 0; it < 3000; it++) {
        int a[100], b[100];
        size_t n = (size_t)(rand() % 100);

        for (size_t i = 0; i < n; i++)
            a[i] = b[i] = rand() % 50;
        px_qsort(a, n, sizeof *a, by_value);
        qsort(b, n, sizeof *b, by_value);
        CHECK(memcmp(a, b, n * sizeof *a) == 0);
        int key = rand() % 60;
        int *m = px_bsearch(&key, a, n, sizeof *a, by_value);
        int *t = bsearch(&key, a, n, sizeof *a, by_value);
        CHECK((m == NULL) == (t == NULL) && (m == NULL || *m == key));
    }
}

int main(void)
{
    srand(24);
    test_string();
    test_ctype();
    test_stdlib();
    printf("%ld checks, %ld failures\n", checks, failures);
    return failures != 0;
}
