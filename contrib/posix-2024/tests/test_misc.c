/* libgen, search, fnmatch, inttypes and arpa/inet, compared with libc. */
#include "px_fnmatch.h"
#include "px_inet.h"
#include "px_inttypes.h"
#include "px_libgen.h"
#include "px_search.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char *__xpg_basename(char *);
char *dirname(char *);

static long checks, failures;

#define CHECK(cond) do { \
    checks++; \
    if (!(cond) && failures++ < 20) \
        printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
} while (0)

static void random_from(char *s, const char *set, int max)
{
    int n = rand() % max, k = (int)strlen(set);

    for (int i = 0; i < n; i++)
        s[i] = set[rand() % k];
    s[n] = '\0';
}

static void test_libgen_fnmatch(void)
{
    static const int flags[] = {0, FNM_PATHNAME, FNM_PERIOD, FNM_PATHNAME | FNM_PERIOD, FNM_NOESCAPE};

    for (int it = 0; it < 200000; it++) {
        char p[16], s[16], a[16], b[16];

        random_from(s, "ab./-1[]", 8);
        strcpy(a, s); strcpy(b, s);
        CHECK(strcmp(px_basename(a), __xpg_basename(b)) == 0);
        strcpy(a, s); strcpy(b, s);
        /* a leading "//" is implementation-defined */
        if (strncmp(s, "//", 2) != 0)
            CHECK(strcmp(px_dirname(a), dirname(b)) == 0);

        random_from(p, "ab./*?", 8);
        int f = flags[rand() % 5];
        CHECK(!px_fnmatch(p, s, f) == !fnmatch(p, s, f));
    }
    static const struct { const char *p, *s; int flags, match; } cases[] = {
        {"[abc]", "b", 0, 1}, {"[!abc]", "b", 0, 0}, {"[a-c]x", "bx", 0, 1},
        {"[]a]", "]", 0, 1}, {"[[:digit:]]*", "7up", 0, 1}, {"[[:alpha:]]", "7", 0, 0},
        {"a[", "a[", 0, 1}, {"\\*", "*", 0, 1}, {"\\*", "x", 0, 0}, {"a[/]b", "a/b", FNM_PATHNAME, 0},
        {"*.c", ".x.c", FNM_PERIOD, 0}, {"a/*", "a/.x", FNM_PATHNAME | FNM_PERIOD, 0},
    };
    for (size_t i = 0; i < sizeof cases / sizeof *cases; i++)
        CHECK(!px_fnmatch(cases[i].p, cases[i].s, cases[i].flags) == cases[i].match);
}

static int by_int(const void *a, const void *b)
{
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

static int walked[1000], nwalked, deepest;

static void collect(const void *node, VISIT v, int level)
{
    if (v == postorder || v == leaf)
        walked[nwalked++] = **(int *const *)node;
    if (level > deepest)
        deepest = level;
}

static void test_search(void)
{
    static int values[1000], present[1000];
    void *root = NULL;
    int count = 0;

    for (int i = 0; i < 1000; i++)
        values[i] = i;
    for (int it = 0; it < 60000; it++) {
        int k = rand() % 1000;

        if (rand() % 3 != 0) {
            void *n = px_tsearch(&values[k], &root, by_int);
            CHECK(n && **(int **)n == k);
            count += !present[k];
            present[k] = 1;
        } else {
            void *r = px_tdelete(&values[k], &root, by_int);
            CHECK((r != NULL) == present[k]);
            count -= present[k];
            present[k] = 0;
        }
        int probe = rand() % 1000;
        CHECK((px_tfind(&probe, &root, by_int) != NULL) == present[probe]);
        if (it % 500 == 0) {
            nwalked = deepest = 0;
            px_twalk(root, collect);
            CHECK(nwalked == count && deepest <= 15);
            for (int i = 1; i < nwalked; i++)
                CHECK(walked[i - 1] < walked[i]);
        }
    }

    static char keys[200][8];
    CHECK(px_hcreate(200));
    for (int i = 0; i < 200; i++) {
        sprintf(keys[i], "k%d", i);
        CHECK(px_hsearch((ENTRY){keys[i], &values[i]}, ENTER) != NULL);
    }
    for (int i = 0; i < 200; i++) {
        ENTRY *e = px_hsearch((ENTRY){keys[i], NULL}, FIND);
        CHECK(e && e->data == &values[i]);
    }
    CHECK(px_hsearch((ENTRY){"absent", NULL}, FIND) == NULL);
    px_hdestroy();

    int arr[10], key = 4;
    size_t n = 0;
    px_lsearch(&key, arr, &n, sizeof key, by_int);
    px_lsearch(&key, arr, &n, sizeof key, by_int);
    CHECK(n == 1 && px_lfind(&key, arr, &n, sizeof key, by_int) == arr);

    struct q { struct q *next, *prev; } x, y, z;
    px_insque(&x, NULL); px_insque(&z, &x); px_insque(&y, &x);
    CHECK(x.next == &y && y.next == &z && z.prev == &y);
    px_remque(&y);
    CHECK(x.next == &z && z.prev == &x);
}

static void check_address(int af, const char *text)
{
    unsigned char a[16] = {0}, b[16] = {0};
    int r1 = px_inet_pton(af, text, a), r2 = inet_pton(af, text, b);

    CHECK(r1 == r2 && memcmp(a, b, 16) == 0);
    if (r1 == 1) {
        char m[INET6_ADDRSTRLEN], t[INET6_ADDRSTRLEN];
        CHECK(px_inet_ntop(af, a, m, sizeof m) && inet_ntop(af, b, t, sizeof t) && strcmp(m, t) == 0);
    }
}

static void test_inet(void)
{
    for (int it = 0; it < 200000; it++) {
        char s[48];

        random_from(s, "0123:.f:", 30);
        check_address(AF_INET6, s);
        random_from(s, "01259..", 16);
        check_address(AF_INET, s);

        unsigned char raw[16] = {0};
        char m[INET6_ADDRSTRLEN], t[INET6_ADDRSTRLEN];
        for (int i = 0; i < 16; i++)
            raw[i] = rand() % 3 ? 0 : (rand() % 2 ? 0xff : rand());
        CHECK(px_inet_ntop(AF_INET6, raw, m, sizeof m) && inet_ntop(AF_INET6, raw, t, sizeof t)
              && strcmp(m, t) == 0);
    }
    check_address(AF_INET6, "::ffff:192.168.0.1");
    check_address(AF_INET6, "1:2:3:4:5:6:7:8");
    CHECK(px_htonl(0x01020304) == htonl(0x01020304) && px_ntohl(0x01020304) == ntohl(0x01020304));
    CHECK(px_htons(0x0102) == htons(0x0102) && px_ntohs(0x0102) == ntohs(0x0102));
    CHECK(px_strtoimax("-12", NULL, 10) == -12 && px_strtoumax("ff", NULL, 16) == 255);
    CHECK(px_imaxabs(-5) == 5 && px_imaxdiv(7, 2).rem == 1);
}

int main(void)
{
    srand(24);
    test_libgen_fnmatch();
    test_search();
    test_inet();
    printf("%ld checks, %ld failures\n", checks, failures);
    return failures != 0;
}
