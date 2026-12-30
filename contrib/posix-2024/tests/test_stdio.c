/* <stdio.h>, compared with libc. */
#include "px_stdio.h"
#include <errno.h>
#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static long checks, failures;

#define CHECK(cond) do { \
    checks++; \
    if (!(cond) && failures++ < 20) \
        printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
} while (0)

#define SAME(...) do { \
    char a_[12000], b_[12000]; \
    int n_ = px_snprintf(a_, sizeof a_, __VA_ARGS__); \
    int m_ = snprintf(b_, sizeof b_, __VA_ARGS__); \
    checks++; \
    if (n_ != m_ || strcmp(a_, b_) != 0) \
        if (failures++ < 20) \
            printf("FAIL line %d: '%.200s' / '%.200s'\n", __LINE__, a_, b_); \
} while (0)

#pragma GCC diagnostic ignored "-Wformat"
#pragma GCC diagnostic ignored "-Wformat-truncation"
#pragma GCC diagnostic ignored "-Wformat-security"

static void test_printf(void)
{
    static const char *const flags[] = {"", "-", "+", " ", "#", "0", "-+", "0#", "+ 0", "-#0"};
    static const long long ints[] = {0, 1, -1, 7, 255, 4096, -32768, INT_MAX, INT_MIN, LLONG_MAX, LLONG_MIN};
    static const double floats[] = {0.0, -0.0, 1.0, -1.5, 0.5, 2.5, 3.14159265358979, 100000.0, 1000000.0,
        1e-4, 1e-5, 9.9999999, 1e22, 1e23, 1.7976931348623157e308, 4.9406564584124654e-324,
        123456789.125, INFINITY, -INFINITY, 0.1};
    char fmt[64];

    for (size_t f = 0; f < sizeof flags / sizeof *flags; f++)
        for (int w = 0; w <= 14; w += 7)
            for (int p = -1; p <= 12; p += p < 3 ? 1 : 9) {
                char spec[32];

                if (p < 0)
                    snprintf(spec, sizeof spec, "%%%s%d", flags[f], w);
                else
                    snprintf(spec, sizeof spec, "%%%s%d.%d", flags[f], w, p);
                for (size_t i = 0; i < sizeof ints / sizeof *ints; i++)
                    for (const char *c = "diuoxX"; *c; c++) {
                        snprintf(fmt, sizeof fmt, "[%sll%c]", spec, *c);
                        SAME(fmt, ints[i]);
                        snprintf(fmt, sizeof fmt, "[%shh%c]", spec, *c);
                        SAME(fmt, (int)ints[i]);
                    }
                for (size_t i = 0; i < sizeof floats / sizeof *floats; i++)
                    for (const char *c = "fFeEgGaA"; *c; c++) {
                        snprintf(fmt, sizeof fmt, "[%s%c]", spec, *c);
                        SAME(fmt, floats[i]);
                    }
                snprintf(fmt, sizeof fmt, "[%ss]", spec);
                SAME(fmt, "hello");
                snprintf(fmt, sizeof fmt, "[%sc]", spec);
                SAME(fmt, 'x');
            }
    for (int it = 0; it < 20000; it++) {
        uint64_t bits = (uint64_t)rand() << 62 ^ (uint64_t)rand() << 31 ^ (uint64_t)rand();
        double d;
        memcpy(&d, &bits, sizeof d);
        int p = rand() % 25;
        if (isnan(d))
            continue;
        SAME("%.*e|%.*g|%a|%.*a", p, d, p, d, d, p % 14, d);
        if (it % 10 == 0) {
            SAME("%.*f", p, d);
            long double l = (long double)d * (1.0L + rand() * 1e-12L);
            SAME("%.*Le|%.*Lg|%La", p, l, p, l, l);
        }
    }
    SAME("%.30Lf %Le %Lg", LDBL_MIN, LDBL_MAX, 1.0L / 3);
    SAME("%.400f", 4.9406564584124654e-324);
    SAME("%*d|%-*d|%.*f", -6, 3, 6, 4, -1, 2.5);
    SAME("%2$s %1$d %2$s", 5, "pos");
    SAME("%2$*1$d|%3$.*1$f", 8, 42, 1.5);
    SAME("%p %p %%", (void *)0, (void *)&checks);
    SAME("%zu %td %jd", (size_t)-1, (ptrdiff_t)-3, (intmax_t)-4);
    int n1 = 0, n2 = 0;
    char buf[8];
    px_snprintf(buf, sizeof buf, "abc%ndef", &n1);
    snprintf(buf, sizeof buf, "abc%ndef", &n2);
    CHECK(n1 == n2);
    CHECK(px_snprintf(buf, 4, "%d", 123456) == 6 && strcmp(buf, "123") == 0);
    CHECK(px_snprintf(NULL, 0, "%s", "abc") == 3);
}

#define SCAN(type, fmt, input) do { \
    type a_, b_; \
    memset(&a_, 0, sizeof a_); memset(&b_, 0, sizeof b_); \
    int n_ = -7, m_ = -7; \
    int r_ = px_sscanf(input, fmt "%n", &a_, &n_); \
    int s_ = sscanf(input, fmt "%n", &b_, &m_); \
    checks++; \
    if (r_ != s_ || n_ != m_ || (r_ == 1 && memcmp(&a_, &b_, sizeof a_) != 0)) \
        if (failures++ < 20) \
            printf("FAIL scan %s on '%s': %d/%d, %d/%d\n", fmt, input, r_, s_, n_, m_); \
} while (0)

struct text { char s[64]; };

static void test_scanf(void)
{
    static const char *const inputs[] = {"", "  ", "0", "42", "-17", "+5", "0x1F", "0x", "010", "  12abc",
        "abc def", "3.5", "-2.5e3", "1e", "1e+", ".5", ".", "inf", "nan", "infinity", "infin", "0x1.8p1",
        "100er", "-", "%", "a1b2", "[x]", "   zz  "};

    for (size_t i = 0; i < sizeof inputs / sizeof *inputs; i++) {
        const char *in = inputs[i];

        SCAN(int, "%d", in);
        /* For a bare "0x" and a short %2c, ISO C asks for a matching failure; glibc differs. */
        if (strcmp(in, "0x") != 0) {
            SCAN(int, "%i", in);
            SCAN(unsigned, "%x", in);
        }
        SCAN(unsigned, "%o", in);
        SCAN(long long, "%3lld", in);
        SCAN(struct text, "%s", in);
        if (strlen(in) != 1)
            SCAN(struct text, "%2c", in);
        SCAN(struct text, "%[a-z0-9]", in);
        SCAN(struct text, "%[^ ]", in);
        SCAN(struct text, " %5s", in);
        if (!strchr(in, 'e') && !strchr(in, '-') && strncmp(in, "0x", 2) != 0) {
            SCAN(float, "%f", in);
            SCAN(double, "%lf", in);
        }
    }
    int a = 0, b = 0;
    char w[16], *m = NULL;
    CHECK(px_sscanf("12:34 word", "%d:%d %ms", &a, &b, &m) == 3 && a == 12 && b == 34 && !strcmp(m, "word"));
    free(m);
    CHECK(px_sscanf("7 8", "%2$d %1$d", &a, &b) == 2 && a == 8 && b == 7);
    CHECK(px_sscanf("skip 9", "%*s %d", &a) == 1 && a == 9);
    CHECK(px_sscanf("", "%15s", w) == EOF);
    double d;
    CHECK(px_sscanf("-2.5e3", "%lf", &d) == 1 && d == -2500);
    CHECK(px_sscanf("0x1.8p1", "%lf", &d) == 1 && d == 3);
}

static void test_files(void)
{
    char path[] = "/tmp/pxstdioXXXXXX", buf[64], *line = NULL;
    size_t cap = 0;

    close(mkstemp(path));
    px_FILE *f = px_fopen(path, "w+");
    CHECK(f != NULL && px_fputs("first\nsecond\n", f) == 0 && px_fprintf(f, "%d\n", 33) == 3);
    CHECK(px_ftell(f) == 16 && px_fseek(f, 0, SEEK_SET) == 0);
    CHECK(px_fgets(buf, sizeof buf, f) && !strcmp(buf, "first\n"));
    CHECK(px_ftell(f) == 6);
    CHECK(px_getline(&line, &cap, f) == 7 && !strcmp(line, "second\n"));
    int v = 0;
    CHECK(px_fscanf(f, "%d", &v) == 1 && v == 33);
    CHECK(px_fgetc(f) == '\n' && px_fgetc(f) == EOF && px_feof(f) && !px_ferror(f));
    CHECK(px_ungetc('z', f) == 'z' && !px_feof(f) && px_getc(f) == 'z');
    off_t mark;
    px_rewind(f);
    CHECK(px_fread(buf, 1, 5, f) == 5 && px_fgetpos(f, &mark) == 0 && mark == 5);
    CHECK(px_fwrite("!", 1, 1, f) == 1 && px_fsetpos(f, &mark) == 0 && px_fgetc(f) == '!');
    CHECK(px_fclose(f) == 0);

    f = px_fopen(path, "a");
    CHECK(f && px_fputc('A', f) == 'A' && px_fgetc(f) == EOF && px_ferror(f));
    px_clearerr(f);
    CHECK(!px_ferror(f) && px_fclose(f) == 0);
    CHECK(px_fopen(path, "wx") == NULL && errno == EEXIST);
    CHECK(px_fopen(path, "q") == NULL && errno == EINVAL);

    /* large data, random chunk sizes, against libc */
    static char data[100000], back[100000];
    for (size_t i = 0; i < sizeof data; i++)
        data[i] = (char)(rand() % 251);
    f = px_fopen(path, "w");
    for (size_t done = 0; done < sizeof data;) {
        size_t n = (size_t)(rand() % 9000);
        if (n > sizeof data - done)
            n = sizeof data - done;
        CHECK(px_fwrite(data + done, 1, n, f) == n);
        done += n;
    }
    px_fclose(f);
    FILE *g = fopen(path, "r");
    CHECK(fread(back, 1, sizeof back, g) == sizeof back && !memcmp(data, back, sizeof data));
    fclose(g);
    f = px_fopen(path, "r");
    for (int it = 0; it < 500; it++) {
        long at = rand() % 90000;
        size_t n = (size_t)(rand() % 5000);
        CHECK(px_fseek(f, at, SEEK_SET) == 0 && px_fread(back, 1, n, f) == n && !memcmp(back, data + at, n));
        CHECK(px_ftell(f) == at + (long)n);
    }
    px_fclose(f);

    char path2[64];
    snprintf(path2, sizeof path2, "%s.new", path);
    CHECK(px_rename(path, path2) == 0 && px_remove(path2) == 0 && px_remove(path2) == -1);

    char *out = NULL;
    size_t len = 0;
    f = px_open_memstream(&out, &len);
    for (int i = 0; i < 100; i++)
        px_fprintf(f, "%d,", i);
    CHECK(px_fflush(f) == 0 && len == 290 && !strncmp(out, "0,1,2,", 6));
    CHECK(px_fclose(f) == 0 && strlen(out) == 290);
    free(out);

    char region[16] = "hello";
    f = px_fmemopen(region, sizeof region, "r+");
    CHECK(px_fgetc(f) == 'h' && px_fseek(f, 0, SEEK_SET) == 0 && px_fputs("J", f) == 0);
    CHECK(px_fclose(f) == 0 && region[0] == 'J');
    f = px_fmemopen(region, 4, "w");
    CHECK(px_fputs("abcdefgh", f) == 0 && px_fflush(f) == EOF);
    px_fclose(f);

    f = px_tmpfile();
    CHECK(f && px_fputs("tmp", f) == 0 && px_fseek(f, 0, SEEK_SET) == 0 && px_fgetc(f) == 't');
    px_fclose(f);

    f = px_popen("echo piped", "r");
    CHECK(f && px_fgets(buf, sizeof buf, f) && !strcmp(buf, "piped\n") && px_pclose(f) == 0);
    f = px_popen("read x; test \"$x\" = yes", "w");
    CHECK(f && px_fputs("yes\n", f) == 0 && px_pclose(f) == 0);
    CHECK(px_fileno(px_stdin) == 0 && px_fileno(px_stdout) == 1);
    CHECK(px_tmpnam(NULL) != NULL && !strcmp(px_ctermid(NULL), "/dev/tty"));
    free(line);
}

int main(void)
{
    srand(24);
    test_printf();
    test_scanf();
    test_files();
    printf("%ld checks, %ld failures\n", checks, failures);
    return failures != 0;
}
