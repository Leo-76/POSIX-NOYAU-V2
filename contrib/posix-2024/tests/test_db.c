/* pwd, grp, locale, syslog, glob and regex, compared with libc. */
#include "px_glob.h"
#include "px_grp.h"
#include "px_locale.h"
#include "px_pwd.h"
#include "px_regex.h"
#include "px_syslog.h"
#include "../src/syslog/state.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>

static long checks, failures;

#define CHECK(cond) do { \
    checks++; \
    if (!(cond) && failures++ < 20) \
        printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
} while (0)

static void test_users(void)
{
    struct passwd *p, copy, *result;
    char buf[4096], small[4];
    int n = 0;

    setpwent();
    while ((p = getpwent()) != NULL && n < 100) {
        n++;
        CHECK(px_getpwnam_r(p->pw_name, &copy, buf, sizeof buf, &result) == 0 && result != NULL);
        CHECK(result && copy.pw_uid == p->pw_uid && !strcmp(copy.pw_dir, p->pw_dir)
              && !strcmp(copy.pw_shell, p->pw_shell));
    }
    endpwent();
    CHECK(px_getpwuid(0) && !strcmp(px_getpwuid(0)->pw_name, "root"));
    CHECK(px_getpwnam("no-such-user-px") == NULL);
    CHECK(px_getpwnam_r("root", &copy, small, sizeof small, &result) == ERANGE && result == NULL);
    px_setpwent();
    CHECK(px_getpwent() != NULL);
    px_endpwent();

    struct group *g, gc, *gr;
    setgrent();
    for (n = 0; (g = getgrent()) != NULL && n < 100; n++) {
        CHECK(px_getgrnam_r(g->gr_name, &gc, buf, sizeof buf, &gr) == 0 && gr != NULL);
        CHECK(gr && gc.gr_gid == g->gr_gid);
        for (int i = 0; gr && (g->gr_mem[i] || gc.gr_mem[i]); i++) {
            CHECK(g->gr_mem[i] && gc.gr_mem[i] && !strcmp(g->gr_mem[i], gc.gr_mem[i]));
            if (!g->gr_mem[i] || !gc.gr_mem[i])
                break;
        }
    }
    endgrent();
    CHECK(px_getgrgid(0) && !strcmp(px_getgrgid(0)->gr_name, "root"));
    CHECK(px_getgrent() != NULL);
    px_endgrent();
}

static void test_locale(void)
{
    CHECK(!strcmp(px_setlocale(LC_ALL, ""), "C") && px_setlocale(LC_ALL, "xx_XX") == NULL);
    CHECK(!strcmp(px_localeconv()->decimal_point, "."));
    locale_t l = px_newlocale(LC_ALL_MASK, "POSIX", (locale_t)0);
    CHECK(l != (locale_t)0 && px_uselocale(l) == LC_GLOBAL_LOCALE);
    CHECK(px_uselocale(LC_GLOBAL_LOCALE) == l && !strcmp(px_getlocalename_l(LC_CTYPE, l), "C"));
    locale_t d = px_duplocale(l);
    px_freelocale(d);
    px_freelocale(l);
    CHECK(px_newlocale(LC_ALL_MASK, "zz", (locale_t)0) == (locale_t)0 && errno == ENOENT);
}

static void test_syslog(const char *dir)
{
    struct sockaddr_un a = {.sun_family = AF_UNIX};
    static char path[96];
    char msg[512];
    int server = socket(AF_UNIX, SOCK_DGRAM, 0);

    snprintf(path, sizeof path, "%s/log", dir);
    strcpy(a.sun_path, path);
    CHECK(bind(server, (struct sockaddr *)&a, sizeof a) == 0);
    px_logstate.path = path;
    px_openlog("pxtest", LOG_PID, LOG_DAEMON);
    errno = ENOENT;
    px_syslog(LOG_WARNING, "n=%d %m 100%%", 5);
    ssize_t n = recv(server, msg, sizeof msg - 1, MSG_DONTWAIT);
    CHECK(n > 0);
    msg[n > 0 ? n : 0] = '\0';
    CHECK(!strncmp(msg, "<28>", 4) && strstr(msg, "pxtest[") && strstr(msg, "n=5 No such file or directory 100%"));
    int old = px_setlogmask(LOG_UPTO(LOG_ERR));
    px_syslog(LOG_DEBUG, "hidden");
    CHECK(old == 0xff && recv(server, msg, sizeof msg, MSG_DONTWAIT) < 0);
    px_closelog();
    close(server);
    unlink(path);
}

static void test_glob(void)
{
    static const char *const files[] = {"a.c", "b.c", "c.h", ".hidden", "sub/x.c", "sub/y.h", "s2/z.c", "[q]"};
    static const char *const patterns[] = {"*", "*.c", "?.h", "*/*.c", "sub/*", "s*/", "[ab].c", ".*",
        "nothing*", "sub/x.c", "nope", "\\[q\\]", "*/", "./*.h", "su?/[!x]*", "*//*.c", "["};
    static const int flags[] = {0, GLOB_MARK, GLOB_NOCHECK, GLOB_NOESCAPE};

    CHECK(mkdir("sub", 0700) == 0 && mkdir("s2", 0700) == 0);
    for (size_t i = 0; i < sizeof files / sizeof *files; i++)
        close(open(files[i], O_CREAT | O_WRONLY, 0600));
    for (size_t i = 0; i < sizeof patterns / sizeof *patterns; i++)
        for (size_t f = 0; f < 4; f++) {
            /* glibc appends a second slash here */
            if (flags[f] == GLOB_MARK && !strcmp(patterns[i], "*/"))
                continue;
            glob_t a, b;
            int r = px_glob(patterns[i], flags[f], NULL, &a), s = glob(patterns[i], flags[f], NULL, &b);

            CHECK(r == s);
            if (r == 0 && s == 0) {
                CHECK(a.gl_pathc == b.gl_pathc);
                for (size_t k = 0; k < a.gl_pathc && k < b.gl_pathc; k++) {
                    CHECK(!strcmp(a.gl_pathv[k], b.gl_pathv[k]));
                    if (strcmp(a.gl_pathv[k], b.gl_pathv[k]))
                        printf("  %s: %s / %s\n", patterns[i], a.gl_pathv[k], b.gl_pathv[k]);
                }
            }
            if (r != s)
                printf("  glob %s flags %d: %d/%d\n", patterns[i], flags[f], r, s);
            px_globfree(&a);
            globfree(&b);
        }
    glob_t g = {.gl_offs = 2};
    CHECK(px_glob("*.c", GLOB_DOOFFS, NULL, &g) == 0 && px_glob("*.h", GLOB_DOOFFS | GLOB_APPEND, NULL, &g) == 0);
    CHECK(g.gl_pathc == 3 && !g.gl_pathv[0] && !strcmp(g.gl_pathv[4], "c.h") && !g.gl_pathv[5]);
    px_globfree(&g);
}

/* Compares one pattern and subject; `subs` also compares subexpressions. */
static void same_regex(const char *pattern, const char *s, int cflags, int eflags, int subs)
{
    px_regex_t mine;
    regex_t theirs;
    int a = px_regcomp(&mine, pattern, cflags), b = regcomp(&theirs, pattern, cflags);

    checks++;
    if ((a == 0) != (b == 0)) {
        if (failures++ < 20)
            printf("FAIL regcomp '%s' %d: %d/%d\n", pattern, cflags, a, b);
    } else if (a == 0) {
        regmatch_t m[10], t[10];
        int r = px_regexec(&mine, s, 10, m, eflags), q = regexec(&theirs, s, 10, t, eflags);
        int last = subs ? 9 : 0, bad = r != q;

        for (int i = 0; !bad && r == 0 && i <= last; i++)
            bad = m[i].rm_so != t[i].rm_so || m[i].rm_eo != t[i].rm_eo;
        if (bad && failures++ < 20)
            printf("FAIL regexec '%s' on '%s' c=%d e=%d: %d(%d,%d)/%d(%d,%d)\n", pattern, s, cflags,
                   eflags, r, r ? -1 : (int)m[0].rm_so, r ? -1 : (int)m[0].rm_eo, q,
                   q ? -1 : (int)t[0].rm_so, q ? -1 : (int)t[0].rm_eo);
    }
    if (a == 0)
        px_regfree(&mine);
    if (b == 0)
        regfree(&theirs);
}

static void test_regex(void)
{
    static const char *const ere[] = {"a", "a*", "a+b", "(a|ab)(c|bcd)", "^ab$", "a.c", "[a-c]+", "[^a]+",
        "a{2,3}", "(ab)*c", "x?y", "[[:digit:]]+", "a|b|c", "(a(b)c)d", "^$", "b$", "(a*)*b", ".*", "a\\.b"};
    static const char *const bre[] = {"a*", "\\(ab\\)*c", "a\\{2\\}", "^*a", "a+", "(a)", "\\(a*\\)b\\1",
        "\\(.\\)\\1", "x$y", "a^b", "[]a]"};
    static const char *const subjects[] = {"", "a", "ab", "abc", "abcd", "aaab", "xabcabc", "123 45", "aXbYc",
        "a.b", "aabaa", "*a", "a+b", "(a)", "x$y", "a^b", "]", "ab\nab", "ABC"};
    static const char *const bad[] = {"(", "a{", "[a", "a{2,1}", "\\", "[[:no:]]", "*a", "[z-a]"};

    for (size_t j = 0; j < sizeof subjects / sizeof *subjects; j++) {
        for (size_t i = 0; i < sizeof ere / sizeof *ere; i++) {
            same_regex(ere[i], subjects[j], REG_EXTENDED, 0, i == 7 || i == 9 || i == 13);
            same_regex(ere[i], subjects[j], REG_EXTENDED | REG_ICASE | REG_NEWLINE, 0, 0);
            same_regex(ere[i], subjects[j], REG_EXTENDED, REG_NOTBOL | REG_NOTEOL, 0);
        }
        for (size_t i = 0; i < sizeof bre / sizeof *bre; i++)
            same_regex(bre[i], subjects[j], 0, 0, 1);
    }
    for (size_t i = 0; i < sizeof bad / sizeof *bad; i++)
        same_regex(bad[i], "a", REG_EXTENDED, 0, 0);

    /* random patterns: the whole match must be the same */
    for (int it = 0; it < 100000; it++) {
        static const char *const bits[] = {"a", "b", "c", ".", "*", "+", "?", "(", ")", "|", "[ab]", "[^a]"};
        char p[64] = "", s[16];
        int n = 1 + rand() % 7, len = rand() % 10;
        regex_t probe;

        for (int i = 0; i < n; i++)
            strcat(p, bits[rand() % 12]);
        for (int i = 0; i < len; i++)
            s[i] = "abc"[rand() % 3];
        s[len] = '\0';
        /* only patterns the libc accepts: the others are undefined by POSIX */
        if (regcomp(&probe, p, REG_EXTENDED) != 0)
            continue;
        regfree(&probe);
        if (strstr(p, "()") || strstr(p, "(|") || strstr(p, "|)") || strstr(p, "||") || p[0] == '|'
            || p[strlen(p) - 1] == '|' || strpbrk(p, "*+?") == p || strstr(p, "(*") || strstr(p, "|*")
            || strstr(p, "(+") || strstr(p, "|+") || strstr(p, "(?") || strstr(p, "|?"))
            continue;
        same_regex(p, s, REG_EXTENDED, 0, 0);
    }
    px_regex_t re;
    char msg[64];
    CHECK(px_regcomp(&re, "(x)", REG_EXTENDED) == 0 && re.re_nsub == 1);
    px_regfree(&re);
    CHECK(px_regerror(REG_EPAREN, NULL, msg, sizeof msg) > 1 && *msg);
}

int main(void)
{
    char dir[] = "/tmp/pxdbXXXXXX", cmd[64];

    srand(24);
    if (mkdtemp(dir) == NULL || chdir(dir) != 0)
        return 1;
    test_users();
    test_locale();
    test_glob();
    test_syslog(dir);
    test_regex();
    if (chdir("/") == 0) {
        snprintf(cmd, sizeof cmd, "rm -rf %s", dir);
        if (system(cmd) != 0)
            puts("cleanup failed");
    }
    printf("%ld checks, %ld failures\n", checks, failures);
    return failures != 0;
}
