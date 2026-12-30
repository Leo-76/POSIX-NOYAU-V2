/* Tests for the rest of <stdlib.h>: differential against libc where behaviour is specified. */
#include "px_stdlib.h"
#include <errno.h>
#include <fcntl.h>
#include <float.h>
#include <limits.h>
#include <math.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

static long checks, failures;

#define CHECK(cond) do { \
    checks++; \
    if (!(cond) && failures++ < 20) \
        printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
} while (0)

static void test_heap(void)
{
    enum { N = 300 };
    static unsigned char *p[N];
    static size_t len[N];

    for (int it = 0; it < 100000; it++) {
        int i = rand() % N;
        size_t n = (size_t)(rand() % (rand() % 500 ? 600 : 3000000));

        for (size_t k = 0; k < len[i]; k += len[i] > 4096 ? 997 : 1)
            CHECK(p[i][k] == (unsigned char)i);
        if (rand() % 3 == 0) {
            size_t keep = n < len[i] ? n : len[i];

            p[i] = px_realloc(p[i], n);
            CHECK(p[i] != NULL && (keep == 0 || p[i][keep - 1] == (unsigned char)i));
        } else {
            size_t align = (size_t)1 << (rand() % 13);

            px_free(p[i]);
            p[i] = rand() % 2 ? px_malloc(n) : px_aligned_alloc(align, n);
            CHECK(p[i] != NULL && (uintptr_t)p[i] % 16 == 0);
        }
        len[i] = n;
        memset(p[i], i, n);
    }
    for (int i = 0; i < N; i++)
        px_free(p[i]);

    unsigned char *z = px_calloc(100, 7);
    for (int i = 0; i < 700; i++)
        CHECK(z[i] == 0);
    px_free(z);
    void *m = NULL;
    CHECK(px_posix_memalign(&m, 4096, 10) == 0 && (uintptr_t)m % 4096 == 0);
    px_free(m);
    CHECK(px_posix_memalign(&m, 3, 10) == EINVAL);
    CHECK(px_malloc(SIZE_MAX) == NULL && errno == ENOMEM);
    CHECK(px_calloc(SIZE_MAX, 2) == NULL);
    CHECK(px_reallocarray(NULL, SIZE_MAX, 2) == NULL);
}

#define SAME_FLOAT(f, s) do { \
    char *e1, *e2; \
    errno = 0; __typeof__(f(s, &e1)) a = px_##f(s, &e1); int r1 = errno; \
    errno = 0; __typeof__(a) b = f(s, &e2); \
    checks++; \
    if (!((isnan(a) && isnan(b)) || (a == b && signbit(a) == signbit(b))) || e1 != e2 \
        || (isinf(b) && errno == ERANGE && r1 != ERANGE)) \
        if (failures++ < 20) \
            printf("FAIL " #f "(\"%.80s\"): %La / %La\n", s, (long double)a, (long double)b); \
} while (0)

static void same_floats(const char *s)
{
    SAME_FLOAT(strtof, s);
    SAME_FLOAT(strtod, s);
    SAME_FLOAT(strtold, s);
}

static void test_float(void)
{
    static const char *const edge[] = {
        "", ".", "-", "e5", ".e1", "0", "-0.0", "1.", ".5", "1e", "1e+", "  -3.25xyz",
        "0x", "0x.p1", "0x1p", "0X1.8P+1", "0x.1", "inf", "-INFINITY", "infin", "nan",
        "NAN(12_a)", "nan(", "1e400", "-1e400", "1e-400", "1e99999999999", "0e99999999999",
        "2.2250738585072011e-308", "4.9406564584124654e-324", "2.4703282292062327e-324",
        "2.4703282292062328e-324", "1.7976931348623157e308", "1.7976931348623159e308",
        "3.4028235e38", "3.4028236e38", "1.4e-45", "7e-46", "9007199254740993",
        "9007199254740993.0000000000000000000000001", "1.00000005960464477539062500",
        "1.18973149535723176502e4932", "1.2e4932", "3.6451995318824746025e-4951",
        "0x1.fffffffffffff8p1023", "0x1p-1075", "0x1.0000000000001p-1075",
    };
    char s[128];

    for (size_t i = 0; i < sizeof edge / sizeof *edge; i++)
        same_floats(edge[i]);
    for (int it = 0; it < 4000; it++) {
        int n = 0, digits = 1 + rand() % 30;
        int range = it % 4 == 0 ? 4960 : it % 2 ? 330 : 45;

        for (int i = 0; i < digits; i++)
            s[n++] = (char)('0' + rand() % 10);
        sprintf(s + n, "e%d", rand() % (2 * range) - range);
        same_floats(s);
        sprintf(s, "0x%x.%08xp%d", rand(), rand(), rand() % 2200 - 1100);
        same_floats(s);
    }
    CHECK(px_atof("2.5") == 2.5);
}

static void test_random(void)
{
    unsigned short a[3] = {1, 2, 3}, b[3] = {1, 2, 3}, seed[3] = {4, 5, 6};
    unsigned short param[7] = {1, 2, 3, 4, 5, 6, 7};

    for (int round = 0; round < 3; round++) {
        if (round == 0) { px_srand48(-77); srand48(-77); }
        if (round == 1) { px_seed48(seed); seed48(seed); }
        if (round == 2) { px_lcong48(param); lcong48(param); }
        for (int i = 0; i < 200; i++) {
            CHECK(px_drand48() == drand48());
            CHECK(px_lrand48() == lrand48());
            CHECK(px_mrand48() == mrand48());
            CHECK(px_erand48(a) == erand48(b));
            CHECK(px_nrand48(a) == nrand48(b));
            CHECK(px_jrand48(a) == jrand48(b));
        }
    }

    int first[5];
    px_srand(9);
    for (int i = 0; i < 5; i++)
        first[i] = px_rand();
    px_srand(9);
    for (int i = 0; i < 5; i++)
        CHECK(px_rand() == first[i] && first[i] >= 0);

    static char state[32];
    char *old = px_initstate(5, state, sizeof state);
    long r = px_random();
    px_srandom(5);
    CHECK(old != NULL && px_random() == r);
    CHECK(px_setstate(old) == state);
    CHECK(px_initstate(1, state, 4) == NULL);
}

static void test_text(void)
{
    for (int i = 0; i < 5000; i++) {
        long v = (long)(int32_t)((uint32_t)rand() * 2u);
        char mine[8];

        strcpy(mine, px_l64a(v));
        CHECK(px_a64l(mine) == v);
        if (v >= 0)
            CHECK(strcmp(mine, l64a(v)) == 0);
        /* POSIX requires sign extension from 32 bits; glibc does not do it. */
        CHECK(px_a64l(mine) == (long)(int32_t)a64l(mine));
    }

    char opts[] = "ro,size=10,bogus=1", *o = opts, *val;
    char *const tokens[] = {"ro", "size", NULL};
    CHECK(px_getsubopt(&o, tokens, &val) == 0 && val == NULL);
    CHECK(px_getsubopt(&o, tokens, &val) == 1 && strcmp(val, "10") == 0);
    CHECK(px_getsubopt(&o, tokens, &val) == -1 && strcmp(val, "bogus=1") == 0 && *o == '\0');

    wchar_t w[16];
    char c[16];
    CHECK(px_mbstowcs(w, "abc", 16) == 3 && px_wcstombs(c, w, 16) == 3 && strcmp(c, "abc") == 0);
    CHECK(px_mbstowcs(NULL, "abcd", 0) == 4 && px_wcstombs(NULL, w, 0) == 3);
    CHECK(px_mblen("a", 1) == 1 && px_mblen("", 1) == 0 && px_wctomb(c, 256) == -1);
}

static void test_env_files(void)
{
    static char pair[] = "PX_B=two";

    CHECK(px_setenv("PX_A", "1", 0) == 0 && strcmp(getenv("PX_A"), "1") == 0);
    CHECK(px_setenv("PX_A", "2", 0) == 0 && strcmp(px_getenv("PX_A"), "1") == 0);
    CHECK(px_setenv("PX_A", "3", 1) == 0 && strcmp(px_getenv("PX_A"), "3") == 0);
    CHECK(px_putenv(pair) == 0 && px_getenv("PX_B") == pair + 5);
    CHECK(px_unsetenv("PX_A") == 0 && px_getenv("PX_A") == NULL && getenv("PX_A") == NULL);
    CHECK(px_setenv("A=B", "x", 1) == -1 && errno == EINVAL);
    CHECK(px_secure_getenv("PX_B") != NULL);

    char dir[] = "/tmp/pxXXXXXX", path[PATH_MAX], bad[] = "nox";
    CHECK(px_mkdtemp(dir) == dir);
    snprintf(path, sizeof path, "%s/fXXXXXX", dir);
    int fd = px_mkstemp(path);
    CHECK(fd >= 0);
    close(fd);
    CHECK(px_mkstemp(bad) == -1 && errno == EINVAL);

    char link1[PATH_MAX], loop[PATH_MAX], in[PATH_MAX];
    snprintf(link1, sizeof link1, "%s/l", dir);
    snprintf(loop, sizeof loop, "%s/loop", dir);
    CHECK(symlink(strrchr(path, '/') + 1, link1) == 0 && symlink("loop", loop) == 0);
    const char *suffixes[] = {"l", ".", "../", "./l", "l/", "missing", "loop", "//l"};
    for (size_t i = 0; i < sizeof suffixes / sizeof *suffixes; i++) {
        char mine[PATH_MAX], theirs[PATH_MAX];

        snprintf(in, sizeof in, "%s/%s", dir, suffixes[i]);
        errno = 0; char *a = px_realpath(in, mine); int e1 = errno;
        errno = 0; char *b = realpath(in, theirs); int e2 = errno;
        CHECK((a == NULL) == (b == NULL));
        CHECK(a != NULL && b != NULL ? strcmp(a, b) == 0 : e1 == e2);
    }
    unlink(link1); unlink(loop); unlink(path); rmdir(dir);

    int m = px_posix_openpt(O_RDWR | O_NOCTTY);
    CHECK(m >= 0 && px_grantpt(m) == 0 && px_unlockpt(m) == 0);
    CHECK(strcmp(px_ptsname(m), ptsname(m)) == 0);
    close(m);
}

static void handler_one(void) { if (write(1, "", 0) == 0) _exit(11); }

/* Runs f in a child and returns its wait status. */
static int in_child(void (*f)(void))
{
    int status = 0;
    pid_t pid;

    fflush(NULL);
    pid = fork();
    if (pid == 0) {
        f();
        _exit(99);
    }
    waitpid(pid, &status, 0);
    return status;
}

static void do_exit(void) { px_atexit(handler_one); px_exit(3); }
static void do_quick(void) { px_at_quick_exit(handler_one); px_quick_exit(3); }
static void do_plain(void) { px_atexit(handler_one); px__Exit(5); }
static void do_abort(void) { signal(SIGABRT, SIG_IGN); px_abort(); }

static void test_process(void)
{
    CHECK(WEXITSTATUS(in_child(do_exit)) == 11);
    CHECK(WEXITSTATUS(in_child(do_quick)) == 11);
    CHECK(WEXITSTATUS(in_child(do_plain)) == 5);
    int st = in_child(do_abort);
    CHECK(WIFSIGNALED(st) && WTERMSIG(st) == SIGABRT);
    CHECK(px_system(NULL) != 0);
    CHECK(WEXITSTATUS(px_system("exit 7")) == 7);
}

int main(void)
{
    srand(24);
    test_heap();
    test_float();
    test_random();
    test_text();
    test_env_files();
    test_process();
    printf("%ld checks, %ld failures\n", checks, failures);
    return failures != 0;
}
