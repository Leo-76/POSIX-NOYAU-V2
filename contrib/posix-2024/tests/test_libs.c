/* The smaller libraries, compared with the libc where it offers the same. */
#include "px_aio.h"
#include "px_assert.h"
#include "px_complex.h"
#include "px_devctl.h"
#include "px_dirent.h"
#include "px_endian.h"
#include "px_fmtmsg.h"
#include "px_ftw.h"
#include "px_iconv.h"
#include "px_langinfo.h"
#include "px_libintl.h"
#include "px_math.h"
#include "px_monetary.h"
#include "px_ndbm.h"
#include "px_nl_types.h"
#include "px_setjmp.h"
#include "px_stdatomic.h"
#include "px_stdlib.h"
#include "px_uchar.h"
#include "px_wordexp.h"
#include <aio.h>
#include <endian.h>
#include <errno.h>
#include <fcntl.h>
#include <fmtmsg.h>
#include <ftw.h>
#include <iconv.h>
#include <langinfo.h>
#include <monetary.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include <wordexp.h>

static long checks, failures;

#define CHECK(cond) do { \
    checks++; \
    if (!(cond) && failures++ < 30) \
        printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
} while (0)

static char dir[] = "/tmp/px-libs-XXXXXX";

static void write_file(const char *path, const char *text)
{
    FILE *f = fopen(path, "w");

    fputs(text, f);
    fclose(f);
}

static void test_macros(void)
{
    static const double d[] = {0.0, -0.0, 1.5, -1e300, 4.9e-324, 1.0 / 0.0, -1.0 / 0.0, __builtin_nan("")};

    for (size_t i = 0; i < sizeof d / sizeof *d; i++) {
        float f = (float)d[i];
        long double l = d[i];
        CHECK(px_fpclassify(d[i]) == fpclassify(d[i]) && px_fpclassify(f) == fpclassify(f));
        CHECK(px_fpclassify(l) == fpclassify(l));
        CHECK(px_signbit(d[i]) == !!signbit(d[i]) && px_isfinite(d[i]) == !!isfinite(d[i]));
        for (size_t k = 0; k < sizeof d / sizeof *d; k++)
            CHECK(px_isless(d[i], d[k]) == isless(d[i], d[k]) && px_isunordered(d[i], d[k]) == isunordered(d[i], d[k])
                  && px_islessgreater(d[i], d[k]) == islessgreater(d[i], d[k]));
    }
    CHECK(creal(PX_CMPLX(1, 2)) == 1 && cimag(PX_CMPLX(1, 2)) == 2);

    atomic_int a;
    int expected = 5;
    px_atomic_init(&a, 5);
    CHECK(px_atomic_fetch_add(&a, 3) == 5 && px_atomic_load(&a) == 8);
    CHECK(!px_atomic_compare_exchange_strong(&a, &expected, 1) && expected == 8);
    CHECK(px_atomic_compare_exchange_strong(&a, &expected, 1) && px_atomic_exchange(&a, 2) == 1);
    CHECK(px_atomic_fetch_or(&a, 4) == 2 && px_atomic_fetch_and(&a, 3) == 6 && px_atomic_fetch_xor(&a, 1) == 2);
    CHECK(px_atomic_fetch_sub(&a, 1) == 3 && px_atomic_load(&a) == 2 && px_atomic_is_lock_free(&a));
    atomic_flag flag = ATOMIC_FLAG_INIT;
    CHECK(!px_atomic_flag_test_and_set(&flag) && px_atomic_flag_test_and_set(&flag));
    px_atomic_flag_clear(&flag);
    CHECK(!px_atomic_flag_test_and_set(&flag));

    for (int i = 0; i < 1000; i++) {
        uint64_t v = (uint64_t)rand() << 42 ^ (uint64_t)rand() << 21 ^ (uint64_t)rand();
        CHECK(px_htobe16((uint16_t)v) == htobe16((uint16_t)v) && px_be16toh((uint16_t)v) == be16toh((uint16_t)v));
        CHECK(px_htole16((uint16_t)v) == htole16((uint16_t)v) && px_le16toh((uint16_t)v) == le16toh((uint16_t)v));
        CHECK(px_htobe32((uint32_t)v) == htobe32((uint32_t)v) && px_be32toh((uint32_t)v) == be32toh((uint32_t)v));
        CHECK(px_htole32((uint32_t)v) == htole32((uint32_t)v) && px_le32toh((uint32_t)v) == le32toh((uint32_t)v));
        CHECK(px_htobe64(v) == htobe64(v) && px_be64toh(v) == be64toh(v));
        CHECK(px_htole64(v) == htole64(v) && px_le64toh(v) == le64toh(v));
    }
    px_assert(checks > 0);
    pid_t pid = fork();
    if (pid == 0) {
        close(2);
        px_assert(checks < 0);
        _exit(0);
    }
    int status;
    waitpid(pid, &status, 0);
    CHECK(WIFSIGNALED(status) && WTERMSIG(status) == SIGABRT);
}

static px_jmp_buf jump;
static px_sigjmp_buf sigjump;

static __attribute__((noinline)) void deep(int n, int value)
{
    if (n == 0)
        px_longjmp(jump, value);
    deep(n - 1, value);
    checks++;
}

static void test_setjmp(void)
{
    volatile int round = 0;
    int r = px_setjmp(jump);

    if (round < 3) {
        CHECK(r == (round == 0 ? 0 : round == 1 ? 7 : 1));
        round++;
        deep(5, round == 1 ? 7 : 0);
    }
    CHECK(r == 1 && round == 3);

    sigset_t set, now;
    sigemptyset(&set);
    sigprocmask(SIG_SETMASK, &set, NULL);
    volatile int jumped = 0;
    if (px_sigsetjmp(sigjump, 1) == 0) {
        sigaddset(&set, SIGUSR2);
        sigprocmask(SIG_SETMASK, &set, NULL);
        jumped = 1;
        px_siglongjmp(sigjump, 3);
    }
    sigprocmask(SIG_SETMASK, NULL, &now);
    CHECK(jumped && !sigismember(&now, SIGUSR2));
}

static void test_text(void)
{
    static const nl_item items[] = {D_T_FMT, D_FMT, T_FMT, T_FMT_AMPM, AM_STR, PM_STR, DAY_1, DAY_7, ABDAY_3,
        MON_1, MON_12, ABMON_5, RADIXCHAR, THOUSEP, YESEXPR, NOEXPR, CODESET};
    CHECK(*px_nl_langinfo(CRNCYSTR) == '\0');        /* glibc answers "-" */

    for (size_t i = 0; i < sizeof items / sizeof *items; i++)
        CHECK(strcmp(px_nl_langinfo(items[i]), nl_langinfo(items[i])) == 0);

    static const char *const formats[] = {"%n", "%i", "[%11n]", "[%-11n]", "[%#5n]", "[%=*#5n]", "[%.0n]",
        "[%(#5n]", "[%!^n]", "%%", "a%nb", "[%+n]", "[%.4i]"};
    static const double values[] = {0, 1234.567, -1234.567, -0.001, 1e9, 0.5};
    for (size_t i = 0; i < sizeof formats / sizeof *formats; i++)
        for (size_t k = 0; k < sizeof values / sizeof *values; k++) {
            char a[128], b[128];
            ssize_t x = px_strfmon(a, sizeof a, formats[i], values[k]);
            ssize_t y = strfmon(b, sizeof b, formats[i], values[k]);
            checks++;
            if ((x != y || (x >= 0 && strcmp(a, b) != 0)) && failures++ < 30)
                printf("FAIL strfmon %s %g: \"%s\" / \"%s\"\n", formats[i], values[k], a, b);
        }
    char tiny[4];
    CHECK(px_strfmon(tiny, sizeof tiny, "%n", 1000.0) == -1 && errno == E2BIG);

    static const char *const codes[] = {"ASCII", "ISO-8859-1", "UTF-8", "UTF-16LE", "UTF-16BE", "UTF-32LE",
        "UTF-32BE", "UTF-16", "UTF-32"};
    for (int round = 0; round < 40000; round++) {
        const char *from = codes[rand() % 9], *to = codes[rand() % 9];
        char input[24], a[128], b[128];
        size_t n = (size_t)(rand() % 20), got[2], left_in[2], left_out[2];
        int err[2];
        static const char *const samples = "A\xc3\xa9\xe2\x82\xac\xf0\x9f\x98\x80z\x00\xff\xfe\x80\xc0\xed\xa0\x80\xd8\x00";
        for (size_t i = 0; i < n; i++)
            input[i] = rand() % 3 ? samples[rand() % 22] : (char)rand();
        if (round % 2) {                /* a valid UTF-8 prefix */
            memcpy(input, "A\xc3\xa9\xe2\x82\xac\xf0\x9f\x98\x80z", 11);
            n = (size_t)(rand() % 12);
            from = "UTF-8";
        }
        size_t room = rand() % 4 ? sizeof a : (size_t)(rand() % 12);
        px_iconv_t x = px_iconv_open(to, from);
        iconv_t y = iconv_open(to, from);
        char *in = input, *out = a;
        left_in[0] = n;
        left_out[0] = room;
        errno = 0;
        got[0] = px_iconv(x, &in, &left_in[0], &out, &left_out[0]);
        err[0] = got[0] == (size_t)-1 ? errno : 0;
        in = input;
        out = b;
        left_in[1] = n;
        left_out[1] = room;
        errno = 0;
        got[1] = iconv(y, &in, &left_in[1], &out, &left_out[1]);
        err[1] = got[1] == (size_t)-1 ? errno : 0;
        /* glibc waits for more input after some bytes that can never be valid */
        if (err[0] == EILSEQ && err[1] == EINVAL && strcmp(from, "UTF-8") == 0)
            err[1] = EILSEQ;
        /* a byte order mark alone, or units cut short, are reported at different times */
        if (strcmp(from, "UTF-16") != 0 && strcmp(from, "UTF-32") != 0) {
            checks++;
            if (err[0] != err[1] || (err[0] == 0 && (left_in[0] != left_in[1] || left_out[0] != left_out[1]
                    || memcmp(a, b, room - left_out[0]) != 0))) {
                if (failures++ < 30)
                    printf("FAIL iconv %s->%s n=%zu room=%zu: %d %zu %zu / %d %zu %zu [%02x %02x %02x %02x]\n", from,
                           to, n, room, err[0], left_in[0], left_out[0], err[1], left_in[1], left_out[1],
                           (unsigned char)input[0], (unsigned char)input[1], (unsigned char)input[2], (unsigned char)input[3]);
            }
        }
        px_iconv_close(x);
        iconv_close(y);
    }
    CHECK(px_iconv_open("UTF-8", "EBCDIC") == (px_iconv_t)-1 && errno == EINVAL);

    char32_t c32;
    char16_t c16;
    char s[4];
    mbstate_t st = {0};
    CHECK(px_mbrtoc32(&c32, "A", 1, &st) == 1 && c32 == 'A' && px_mbrtoc16(&c16, "", 1, &st) == 0 && c16 == 0);
    CHECK(px_c32rtomb(s, 0xe9, &st) == 1 && (unsigned char)s[0] == 0xe9 && px_c16rtomb(s, 'x', &st) == 1);
    CHECK(px_c32rtomb(s, 0x20ac, &st) == (size_t)-1 && errno == EILSEQ);

    CHECK(strcmp(px_gettext("salut"), "salut") == 0 && strcmp(px_ngettext("un", "des", 1), "un") == 0);
    CHECK(strcmp(px_ngettext("un", "des", 0), "des") == 0 && strcmp(px_textdomain(NULL), "messages") == 0);
    CHECK(strcmp(px_textdomain("app"), "app") == 0 && strcmp(px_bindtextdomain("app", "/x"), "/x") == 0);
    CHECK(strcmp(px_bindtextdomain("app", NULL), "/x") == 0 && px_bind_textdomain_codeset("app", NULL) == NULL);

    char path[256];
    snprintf(path, sizeof path, "%s/cat.msg", dir);
    write_file(path, "$ comment\n$set 1\n1 bonjour\n2 a\\tb\n$quote \"\n$set 2\n5 \"  deux  \"\n");
    nl_catd cat = px_catopen(path, 0);
    CHECK(cat != (nl_catd)-1 && strcmp(px_catgets(cat, 1, 1, "?"), "bonjour") == 0);
    CHECK(strcmp(px_catgets(cat, 1, 2, "?"), "a\tb") == 0 && strcmp(px_catgets(cat, 2, 5, "?"), "  deux  ") == 0);
    CHECK(strcmp(px_catgets(cat, 3, 1, "?"), "?") == 0 && errno == ENOMSG && px_catclose(cat) == 0);
    CHECK(px_catopen("/px/none", 0) == (nl_catd)-1);
}

static char capture[512];

static void stderr_of(void (*fn)(void))
{
    int fds[2], saved = dup(2);
    ssize_t n;

    if (pipe(fds) != 0)
        return;
    dup2(fds[1], 2);
    fn();
    dup2(saved, 2);
    close(fds[1]);
    n = read(fds[0], capture, sizeof capture - 1);
    capture[n > 0 ? n : 0] = '\0';
    close(fds[0]);
    close(saved);
}

static void mine(void) { px_fmtmsg(MM_PRINT, "util:cmd", MM_ERROR, "it failed", "retry", "util:001"); }
static void theirs(void) { fmtmsg(MM_PRINT, "util:cmd", MM_ERROR, "it failed", "retry", "util:001"); }

static void test_fmtmsg(void)
{
    char expected[512];
    static const char *const verbs[][2] = {{"text", "it failed\n"}, {"tag", "util:001\n"},
        {"label:severity:action", "util:cmd: ERROR: TO FIX: retry\n"}};

    stderr_of(theirs);              /* glibc reads MSGVERB only once */
    strcpy(expected, capture);
    stderr_of(mine);
    CHECK(strcmp(capture, expected) == 0);
    for (size_t i = 0; i < 3; i++) {
        setenv("MSGVERB", verbs[i][0], 1);
        stderr_of(mine);
        CHECK(strcmp(capture, verbs[i][1]) == 0);
    }
    setenv("MSGVERB", "bogus", 1);
    stderr_of(mine);
    CHECK(strcmp(capture, expected) == 0);
    unsetenv("MSGVERB");
    CHECK(px_fmtmsg(MM_PRINT, "nolabel", MM_ERROR, "x", NULL, NULL) == MM_NOTOK);
}

static char visits[2][4096];
static int which;

static int record(const char *path, const struct stat *st, int type, struct FTW *info)
{
    char line[512];

    (void)st;
    snprintf(line, sizeof line, "%s %d %d %d\n", path, type, info->base, info->level);
    strcat(visits[which], line);
    return 0;
}

static void test_files(void)
{
    char path[512], cmd[600];

    snprintf(cmd, sizeof cmd, "mkdir -p %s/t/a/b %s/t/c && echo x > %s/t/a/f && echo y > %s/t/a/b/g && "
             "ln -s a %s/t/l && ln -s nowhere %s/t/dangling && ln -s .. %s/t/c/loop", dir, dir, dir, dir, dir, dir, dir);
    CHECK(system(cmd) == 0);
    snprintf(path, sizeof path, "%s/t", dir);
    static const int flags[] = {FTW_PHYS, FTW_PHYS | FTW_DEPTH, FTW_CHDIR | FTW_PHYS, 0, FTW_DEPTH, FTW_MOUNT};
    for (size_t i = 0; i < sizeof flags / sizeof *flags; i++) {
        if (!(flags[i] & FTW_PHYS)) {
            snprintf(cmd, sizeof cmd, "rm -f %s/t/l", dir);
            CHECK(system(cmd) == 0);
        }
        visits[0][0] = visits[1][0] = '\0';
        which = 0;
        int a = px_nftw(path, record, 8, flags[i]);
        which = 1;
        int b = nftw(path, record, 8, flags[i]);
        CHECK(a == b && strcmp(visits[0], visits[1]) == 0);
        if (strcmp(visits[0], visits[1]) != 0)
            printf("--- flags %d\n%s---\n%s", flags[i], visits[0], visits[1]);
    }
    CHECK(px_nftw("/px/none", record, 8, 0) == -1 && errno == ENOENT);

    snprintf(path, sizeof path, "%s/db", dir);
    px_DBM *db = px_dbm_open(path, O_RDWR | O_CREAT, 0600);
    CHECK(db != NULL);
    for (int i = 0; i < 200; i++) {
        char k[16], v[16];
        int n = snprintf(k, sizeof k, "key%d", i), m = snprintf(v, sizeof v, "val%d", i);
        CHECK(px_dbm_store(db, (px_datum){k, (size_t)n}, (px_datum){v, (size_t)m}, PX_DBM_INSERT) == 0);
    }
    CHECK(px_dbm_store(db, (px_datum){"key1", 4}, (px_datum){"z", 1}, PX_DBM_INSERT) == 1);
    CHECK(px_dbm_store(db, (px_datum){"key1", 4}, (px_datum){"z", 1}, PX_DBM_REPLACE) == 0);
    CHECK(px_dbm_delete(db, (px_datum){"key2", 4}) == 0 && px_dbm_delete(db, (px_datum){"key2", 4}) == -1);
    px_dbm_close(db);
    db = px_dbm_open(path, O_RDONLY, 0);
    int count = 0;
    for (px_datum k = px_dbm_firstkey(db); k.dptr != NULL; k = px_dbm_nextkey(db))
        count++;
    px_datum v = px_dbm_fetch(db, (px_datum){"key1", 4});
    CHECK(count == 199 && v.dsize == 1 && *(char *)v.dptr == 'z');
    CHECK(px_dbm_fetch(db, (px_datum){"key2", 4}).dptr == NULL);
    CHECK(px_dbm_store(db, (px_datum){"a", 1}, (px_datum){"b", 1}, PX_DBM_REPLACE) == -1 && px_dbm_error(db));
    CHECK(px_dbm_clearerr(db) == 0 && !px_dbm_error(db));
    px_dbm_close(db);

    px_DIR *d = px_opendir(dir);
    struct dirent entry, *result;
    int entries = 0;
    while (px_readdir_r(d, &entry, &result) == 0 && result != NULL)
        entries++;
    CHECK(entries >= 4);
    px_closedir(d);

    int fds[2], n = 0, info = -1;
    CHECK(pipe(fds) == 0 && write(fds[1], "abc", 3) == 3);
    CHECK(px_posix_devctl(fds[0], FIONREAD, &n, sizeof n, &info) == 0 && n == 3 && info == 0);
    CHECK(px_posix_devctl(-1, FIONREAD, &n, sizeof n, NULL) == EBADF);
    close(fds[0]);
    close(fds[1]);
    unsigned seed = 1;
    CHECK(px_rand_r(&seed) >= 0 && seed != 1);
}

static volatile sig_atomic_t signals;
static void on_signal(int s) { (void)s; signals++; }

static void test_aio(void)
{
    char path[256], a[16] = "", b[16] = "";

    snprintf(path, sizeof path, "%s/aio", dir);
    int fd = open(path, O_RDWR | O_CREAT, 0600);
    struct aiocb w = {.aio_fildes = fd, .aio_buf = "asynchrone", .aio_nbytes = 10};
    const struct aiocb *list[1] = {&w};
    CHECK(px_aio_write(&w) == 0 && px_aio_suspend(list, 1, NULL) == 0);
    CHECK(px_aio_error(&w) == 0 && px_aio_return(&w) == 10 && px_aio_cancel(fd, &w) == AIO_ALLDONE);
    struct aiocb r = {.aio_fildes = fd, .aio_buf = a, .aio_nbytes = 5, .aio_lio_opcode = LIO_READ};
    struct aiocb r2 = {.aio_fildes = fd, .aio_buf = b, .aio_nbytes = 5, .aio_offset = 5, .aio_lio_opcode = LIO_READ};
    struct aiocb *both[2] = {&r, &r2};
    CHECK(px_lio_listio(LIO_WAIT, both, 2, NULL) == 0 && memcmp(a, "async", 5) == 0 && memcmp(b, "hrone", 5) == 0);
    signal(SIGUSR1, on_signal);
    struct sigevent ev = {.sigev_notify = SIGEV_SIGNAL, .sigev_signo = SIGUSR1};
    CHECK(px_lio_listio(LIO_NOWAIT, both, 2, &ev) == 0);
    for (int i = 0; i < 2000 && signals == 0; i++)
        usleep(1000);
    CHECK(signals == 1 && px_aio_return(&r) == 5);
    CHECK(px_aio_fsync(O_SYNC, &w) == 0 && px_aio_suspend(list, 1, NULL) == 0 && px_aio_return(&w) == 0);
    int p[2];
    CHECK(pipe(p) == 0);
    struct aiocb slow = {.aio_fildes = p[0], .aio_buf = a, .aio_nbytes = 1};
    list[0] = &slow;
    CHECK(px_aio_read(&slow) == 0 && px_aio_suspend(list, 1, &(struct timespec){0, 20000000}) == -1 && errno == EAGAIN);
    CHECK(px_aio_error(&slow) == EINPROGRESS && px_aio_cancel(p[0], &slow) == AIO_NOTCANCELED);
    CHECK(write(p[1], "q", 1) == 1 && px_aio_suspend(list, 1, NULL) == 0 && px_aio_return(&slow) == 1 && a[0] == 'q');
    close(p[0]);
    close(p[1]);
    close(fd);
}

static void test_wordexp(void)
{
    static const char *const cases[] = {"a b  c", "'x y' \"z $PXV\" $PXV", "${PXV}_${#PXV} ${NONE:-def}", "*.msg no*such",
        "~ \\$HOME '$HOME'", "$((2+3*4))", "$(echo sub) `echo back`", "\"a|b\" a\\;b", ""};

    setenv("PXV", "un  deux", 1);
    CHECK(chdir(dir) == 0);
    for (size_t i = 0; i < sizeof cases / sizeof *cases; i++) {
        wordexp_t a, b;
        int x = px_wordexp(cases[i], &a, 0), y = wordexp(cases[i], &b, 0);
        checks++;
        if (x != y || (x == 0 && a.we_wordc != b.we_wordc)) {
            failures++;
            printf("FAIL wordexp \"%s\": %d %zu / %d %zu\n", cases[i], x, x ? 0 : a.we_wordc, y, y ? 0 : b.we_wordc);
        } else if (x == 0) {
            for (size_t k = 0; k <= a.we_wordc; k++)
                CHECK(k == a.we_wordc ? a.we_wordv[k] == NULL : strcmp(a.we_wordv[k], b.we_wordv[k]) == 0);
        }
        if (x == 0)
            px_wordfree(&a);
        if (y == 0)
            wordfree(&b);
    }
    wordexp_t w = {.we_offs = 2};
    CHECK(px_wordexp("un", &w, WRDE_DOOFFS) == 0 && px_wordexp("deux", &w, WRDE_DOOFFS | WRDE_APPEND) == 0);
    CHECK(w.we_wordc == 2 && w.we_wordv[0] == NULL && strcmp(w.we_wordv[2], "un") == 0 && strcmp(w.we_wordv[3], "deux") == 0);
    CHECK(px_wordexp("trois", &w, WRDE_DOOFFS | WRDE_REUSE) == 0 && w.we_wordc == 1);
    px_wordfree(&w);
    static const char *const bad[] = {"a|b", "a;b", "a&b", "a<b", "a>b", "(a)", "a)", "{a}", "a\nb"};
    for (size_t i = 0; i < sizeof bad / sizeof *bad; i++)
        CHECK(px_wordexp(bad[i], &w, 0) == WRDE_BADCHAR);
    CHECK(px_wordexp("'open", &w, 0) == WRDE_SYNTAX);
    CHECK(px_wordexp("$UNDEFINED_PX", &w, WRDE_UNDEF) == WRDE_BADVAL);

    /* none of these may run anything */
    static const char *const attacks[] = {"$(touch pwned)", "`touch pwned`", "\"$(touch pwned)\"", "\"`touch pwned`\"",
        "${x:-$(touch pwned)}", "\"${x:-'$(touch pwned)'}\"", "$\\\n(touch pwned)", "$((1))", "$'\\''$(touch pwned)'",
        "$[1]", "${x@P}", "${!x}", "${a[$(touch pwned)]}", "${PATH:x}", "\"'\"$(touch pwned)\"'\""};
    setenv("x", "$(touch pwned)", 1);
    for (size_t i = 0; i < sizeof attacks / sizeof *attacks; i++) {
        int r = px_wordexp(attacks[i], &w, WRDE_NOCMD);
        CHECK(r == WRDE_CMDSUB || r == WRDE_SYNTAX);
        if (r == 0)
            px_wordfree(&w);
    }
    CHECK(access("pwned", F_OK) != 0);
    CHECK(px_wordexp("'$(x)' $PXV ${#PXV} ${NONE:-d} $x", &w, WRDE_NOCMD) == 0 && strcmp(w.we_wordv[0], "$(x)") == 0);
    px_wordfree(&w);
    CHECK(access("pwned", F_OK) != 0 && chdir("/") == 0);
}

int main(void)
{
    char cmd[128];

    srand(11);
    if (mkdtemp(dir) == NULL)
        return 1;
    test_macros();
    test_setjmp();
    test_text();
    test_fmtmsg();
    test_files();
    test_aio();
    test_wordexp();
    snprintf(cmd, sizeof cmd, "rm -rf %s", dir);
    if (system(cmd) != 0)
        failures++;
    printf("%ld checks, %ld failures\n", checks, failures);
    return failures != 0;
}
