#define _GNU_SOURCE
#include <aio.h>
#include <crypt.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdint.h>
#include <time.h>
#include <unistd.h>
#include <wordexp.h>
#include "p17.h"
#include "../include/ndbm.h"
P(crypt) P(wordexp) P(wordfree) P(timer_create) P(timer_settime) P(timer_gettime) P(timer_delete) P(timer_getoverrun)
P(aio_read) P(aio_write) P(aio_error) P(aio_return) P(aio_suspend) P(aio_fsync) P(aio_cancel) P(lio_listio)
P(dbm_open) P(dbm_close) P(dbm_store) P(dbm_fetch) P(dbm_delete) P(dbm_firstkey) P(dbm_nextkey) P(dbm_error)
extern void p17_setkey(const char *);
extern void p17_encrypt(char *, int);
static uint64_t rnd(void) { static uint64_t x = 123456789ULL; x ^= x << 13; x ^= x >> 7; x ^= x << 17; return x; }
static volatile int fired;
static void on_timer(union sigval v) { fired += v.sival_int; }
static void on_signal(int s) { (void)s; fired++; }
static void sleep_ms(int ms) { struct timespec t = {ms / 1000, ms % 1000 * 1000000L}; while (nanosleep(&t, &t)) {} }

int main(void) {
    static const char set[] = "./0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
    for (int i = 0; i < 300; i++) {
        char pw[16] = "", salt[3] = {set[rnd() % 64], set[rnd() % 64], 0};
        int n = (int)(rnd() % 12);
        for (int k = 0; k < n; k++) pw[k] = (char)(1 + rnd() % 127);
        char a[64]; strcpy(a, crypt(pw, salt));
        CHECK(!strcmp(a, p17_crypt(pw, salt)), "crypt %d %s: %s %s", n, salt, a, p17_crypt(pw, salt));
    }
    CHECK(!p17_crypt("x", "!!") && errno == EINVAL, "crypt bad salt");
    /* the classic DES example: key 133457799BBCDFF1, plain 0123456789ABCDEF, cipher 85E813540F0AB405 */
    char key[64], block[64];
    uint64_t k = 0x133457799BBCDFF1ULL, p = 0x0123456789ABCDEFULL, c = 0;
    for (int i = 0; i < 64; i++) key[i] = (char)(k >> (63 - i) & 1), block[i] = (char)(p >> (63 - i) & 1);
    p17_setkey(key); p17_encrypt(block, 0);
    for (int i = 0; i < 64; i++) c = c << 1 | (uint64_t)block[i];
    CHECK(c == 0x85E813540F0AB405ULL, "encrypt %llx", (unsigned long long)c);
    p17_encrypt(block, 1);
    c = 0; for (int i = 0; i < 64; i++) c = c << 1 | (uint64_t)block[i];
    CHECK(c == p, "decrypt %llx", (unsigned long long)c);

    setenv("WV", "one two", 1); unsetenv("NOPE_X");
    const char *words[] = {"a b  c", "$WV \"$WV\" '$WV'", "~ $((2+3*4)) ${NOPE_X:-dflt}", "$(echo sub stitution)", "/et? *.nothing-here", "", "a;b", "a|b", "(x)", "'unterminated", "\"a;b\" c\\;d", "x\ny", "${WV}y `echo bq`"};
    for (size_t i = 0; i < sizeof words / sizeof *words; i++)
        for (int flags = 0; flags <= WRDE_NOCMD; flags += WRDE_NOCMD) {
            wordexp_t a = {0}, b = {0};
            int x = wordexp(words[i], &a, flags), y = p17_wordexp(words[i], &b, flags);
            CHECK(x == y, "wordexp [%s] %d: %d / %d", words[i], flags, x, y);
            if (!x && !y) {
                CHECK(a.we_wordc == b.we_wordc, "wordexp [%s] count %zu %zu", words[i], a.we_wordc, b.we_wordc);
                for (size_t j = 0; j < a.we_wordc && j < b.we_wordc; j++) CHECK(!strcmp(a.we_wordv[j], b.we_wordv[j]), "wordexp [%s] word %zu: %s / %s", words[i], j, a.we_wordv[j], b.we_wordv[j]);
                wordfree(&a); p17_wordfree(&b);
            }
        }
    wordexp_t w = {0};
    w.we_offs = 2;
    CHECK(!p17_wordexp("a", &w, WRDE_DOOFFS) && !p17_wordexp("b c", &w, WRDE_DOOFFS | WRDE_APPEND) && w.we_wordc == 3 && !w.we_wordv[0] && !strcmp(w.we_wordv[4], "c") && !w.we_wordv[5], "wordexp offsets");
    CHECK(p17_wordexp("$NOPE_X", &w, WRDE_UNDEF | WRDE_REUSE) == WRDE_BADVAL, "wordexp undef");

    timer_t t;
    struct sigevent ev = {0};
    ev.sigev_notify = SIGEV_THREAD; ev.sigev_notify_function = on_timer; ev.sigev_value.sival_int = 1;
    CHECK(!p17_timer_create(CLOCK_MONOTONIC, &ev, &t), "timer_create thread");
    struct itimerspec its = {{0, 10000000}, {0, 10000000}}, got;
    CHECK(!p17_timer_settime(t, 0, &its, NULL) && !p17_timer_gettime(t, &got) && got.it_interval.tv_nsec == 10000000, "timer_settime");
    sleep_ms(200);
    CHECK(fired >= 5, "thread timer fired %d", fired);
    CHECK(!p17_timer_delete(t), "timer_delete");
    fired = 0; signal(SIGALRM, on_signal);
    CHECK(!p17_timer_create(CLOCK_REALTIME, NULL, &t), "timer_create default");
    its = (struct itimerspec){{0, 0}, {0, 5000000}};
    p17_timer_settime(t, 0, &its, NULL); sleep_ms(60);
    CHECK(fired == 1 && p17_timer_getoverrun(t) == 0, "signal timer %d", fired);
    p17_timer_delete(t);

    int fd = open("build/test/aio", O_RDWR | O_CREAT | O_TRUNC, 0600);
    char out[] = "asynchronous", in[64] = "";
    struct aiocb cb = {0};
    cb.aio_fildes = fd; cb.aio_buf = out; cb.aio_nbytes = 12; cb.aio_offset = 0;
    const struct aiocb *list[1] = {&cb};
    CHECK(!p17_aio_write(&cb), "aio_write"); p17_aio_suspend(list, 1, NULL);
    CHECK(!p17_aio_error(&cb) && p17_aio_return(&cb) == 12, "aio_write result");
    CHECK(!p17_aio_fsync(O_SYNC, &cb), "aio_fsync"); p17_aio_suspend(list, 1, NULL);
    cb.aio_buf = in; cb.aio_offset = 5; cb.aio_nbytes = 63;
    CHECK(!p17_aio_read(&cb), "aio_read"); p17_aio_suspend(list, 1, NULL);
    CHECK(!p17_aio_error(&cb) && p17_aio_return(&cb) == 7 && !memcmp(in, "hronous", 7), "aio_read result %s", in);
    CHECK(p17_aio_cancel(fd, NULL) == AIO_ALLDONE, "aio_cancel");
    struct aiocb two[2] = {{0}}, *ptr[2] = {&two[0], &two[1]};
    char r1[4] = "", r2[4] = "";
    two[0].aio_fildes = two[1].aio_fildes = fd; two[0].aio_buf = r1; two[1].aio_buf = r2; two[0].aio_nbytes = two[1].aio_nbytes = 3;
    two[1].aio_offset = 3; two[0].aio_lio_opcode = two[1].aio_lio_opcode = LIO_READ;
    CHECK(!p17_lio_listio(LIO_WAIT, ptr, 2, NULL) && !strcmp(r1, "asy") && !strcmp(r2, "nch"), "lio_listio %s %s", r1, r2);
    fired = 0;
    ev.sigev_value.sival_int = 100;
    CHECK(!p17_lio_listio(LIO_NOWAIT, ptr, 2, &ev), "lio_listio nowait");
    sleep_ms(200);
    CHECK(fired == 100, "list notification %d", fired);
    int pipefd[2]; CHECK(!pipe(pipefd), "pipe");
    cb = (struct aiocb){0}; cb.aio_fildes = pipefd[0]; cb.aio_buf = in; cb.aio_nbytes = 2;
    CHECK(!p17_aio_read(&cb) && p17_aio_error(&cb) == EINPROGRESS && p17_aio_cancel(pipefd[0], &cb) == AIO_NOTCANCELED, "pending read on a pipe");
    struct timespec shortwait = {0, 20000000};
    CHECK(p17_aio_suspend(list, 1, &shortwait) == -1 && errno == EAGAIN, "aio_suspend timeout");
    CHECK(write(pipefd[1], "ok", 2) == 2 && !p17_aio_suspend(list, 1, NULL) && p17_aio_return(&cb) == 2, "pipe completes");

    CHECK(!system("rm -f build/test/db.*"), "cleanup");
    DBM *d = p17_dbm_open("build/test/db", O_RDWR | O_CREAT, 0600);
    CHECK(d != NULL, "dbm_open");
    for (int i = 0; i < 3000; i++) { char kk[16], vv[16]; snprintf(kk, 16, "key%d", i); snprintf(vv, 16, "val%d", i * 7); CHECK(!p17_dbm_store(d, (datum){kk, strlen(kk)}, (datum){vv, strlen(vv)}, DBM_INSERT), "store"); }
    CHECK(p17_dbm_store(d, (datum){"key5", 4}, (datum){"z", 1}, DBM_INSERT) == 1 && !p17_dbm_store(d, (datum){"key5", 4}, (datum){"z", 1}, DBM_REPLACE), "insert/replace");
    for (int i = 0; i < 3000; i += 3) { char kk[16]; snprintf(kk, 16, "key%d", i); CHECK(!p17_dbm_delete(d, (datum){kk, strlen(kk)}), "delete"); }
    p17_dbm_close(d);
    d = p17_dbm_open("build/test/db", O_RDONLY, 0);
    int count = 0; for (datum x = p17_dbm_firstkey(d); x.dptr; x = p17_dbm_nextkey(d)) count++;
    CHECK(count == 2000, "keys %d", count);
    datum v = p17_dbm_fetch(d, (datum){"key5", 4});
    CHECK(v.dsize == 1 && *(char *)v.dptr == 'z' && !p17_dbm_fetch(d, (datum){"key3", 4}).dptr && !p17_dbm_error(d), "fetch");
    CHECK(p17_dbm_store(d, (datum){"a", 1}, (datum){"b", 1}, DBM_REPLACE) < 0 && p17_dbm_error(d), "read-only");
    p17_dbm_close(d);
    DONE();
}
