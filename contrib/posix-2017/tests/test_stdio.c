#define _GNU_SOURCE
#include <stdio.h>
#include <wchar.h>
#include <errno.h>
#include <unistd.h>
#include "p17.h"
#undef getc_unlocked
P(fopen) P(fclose) P(fputs) P(fgets) P(fprintf) P(fread) P(fwrite) P(fseek) P(ftell) P(rewind) P(fgetc) P(ungetc) P(feof) P(ferror) P(fflush)
P(setvbuf) P(fdopen) P(freopen) P(fmemopen) P(open_memstream) P(open_wmemstream) P(popen) P(pclose) P(tmpfile) P(fputc) P(getline)
P(free) P(fputws) P(fgetws) P(fwprintf) P(swprintf) P(puts) P(fileno)
PA(fscanf, "__isoc99_fscanf") PA(swscanf, "__isoc99_swscanf") PA(sscanf, "__isoc99_sscanf")
static unsigned rnd(void) { static unsigned x = 12345; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return x; }

int main(void) {
    char path[] = "/tmp/p17sXXXXXX"; close(mkstemp(path));
    char other[] = "/tmp/p17oXXXXXX"; close(mkstemp(other));
    /* the same random operations on a host stream and on ours must observe the same results */
    for (int round = 0; round < 60; round++) {
        FILE *a = fopen(other, "w+"), *b = p17_fopen(path, "w+");
        CHECK(a && b, "open");
        size_t bufsize = round % 3 ? 7 + rnd() % 40 : 4096;
        setvbuf(a, NULL, _IOFBF, bufsize); p17_setvbuf(b, NULL, _IOFBF, bufsize);
        for (int op = 0; op < 400; op++) {
            char x[128], y[128]; memset(x, 0, sizeof x); memset(y, 0, sizeof y);
            unsigned k = rnd() % 8, n = rnd() % 60;
            static int reading; static long dummy; (void)dummy;
            int want = k >= 4;
            if (want != reading) { fseek(a, 0, SEEK_CUR); p17_fseek(b, 0, SEEK_CUR); reading = want; }
            if (k < 2) { for (unsigned i = 0; i < n; i++) x[i] = i % 11 == 10 ? '\n' : 'a' + (char)(rnd() % 26);
                         CHECK(fwrite(x, 1, n, a) == p17_fwrite(x, 1, n, b), "fwrite"); }
            else if (k == 2) { fprintf(a, "%d,%s;", (int)n, "z"); p17_fprintf(b, "%d,%s;", (int)n, "z"); }
            else if (k == 3) { long to = ftell(a) ? (long)(rnd() % (unsigned)ftell(a)) : 0;
                               CHECK(fseek(a, to, SEEK_SET) == p17_fseek(b, to, SEEK_SET), "seek"); }
            else if (k == 4) CHECK(fread(x, 1, n, a) == p17_fread(y, 1, n, b) && !memcmp(x, y, n), "fread");
            else if (k == 5) { char *p = fgets(x, (int)n + 2, a), *q = p17_fgets(y, (int)n + 2, b); CHECK(!p == !q && (!p || !strcmp(x, y)), "fgets %s|%s", x, y); }
            else if (k == 6) { int c = fgetc(a), d = p17_fgetc(b); CHECK(c == d, "fgetc %d %d", c, d); if (c != EOF && rnd() % 2) { ungetc('Q', a); p17_ungetc('Q', b); } }
            else CHECK(!feof(a) == !p17_feof(b), "feof");
            CHECK(ftell(a) == p17_ftell(b), "ftell %ld %ld after op %u", ftell(a), p17_ftell(b), k);
            if (failures > 20) break;
        }
        fclose(a); p17_fclose(b);
        FILE *u = fopen(other, "r"), *v = fopen(path, "r"); int c, d; do { c = fgetc(u); d = fgetc(v); } while (c == d && c != EOF);
        CHECK(c == d, "file contents differ in round %d", round); fclose(u); fclose(v);
    }
    { FILE *f = p17_fopen(path, "w"); p17_fputs("12 word 3.5\nsecond line\n", f); p17_fclose(f);
      f = p17_fopen(path, "r"); int i; char w[20]; double d; CHECK(p17_fscanf(f, "%d %19s %lf", &i, w, &d) == 3 && i == 12 && d == 3.5, "fscanf");
      p17_fgetc(f); char *line = NULL; size_t cap = 0; CHECK(p17_getline(&line, &cap, f) == 12 && !strcmp(line, "second line\n"), "getline"); p17_free(line);
      CHECK(p17_fgetc(f) == EOF && p17_feof(f) && !p17_ferror(f), "eof"); CHECK(p17_fputc('x', f) == EOF && p17_ferror(f), "write to read stream"); p17_fclose(f); }
    errno = 0; CHECK(!p17_fopen("/nonexistent/x", "r") && errno == ENOENT, "fopen error");
    { char *m = NULL; size_t n = 0; FILE *f = p17_open_memstream(&m, &n); p17_fprintf(f, "abc %d", 42); p17_fflush(f); CHECK(n == 6 && !strcmp(m, "abc 42"), "memstream %zu", n);
      for (int i = 0; i < 2000; i++) p17_fputc('z', f); p17_fclose(f); CHECK(n == 2006 && strlen(m) == 2006, "memstream grow"); p17_free(m); }
    { char buf[16] = "hello"; FILE *f = p17_fmemopen(buf, sizeof buf, "r+"); CHECK(p17_fgetc(f) == 'h', "fmemopen read"); p17_fseek(f, 0, SEEK_SET); p17_fputs("J", f); p17_fclose(f); CHECK(!strcmp(buf, "Jello"), "fmemopen write %s", buf); }
    { FILE *f = p17_popen("echo piped", "r"); char b[32] = ""; CHECK(f && p17_fgets(b, 32, f) && !strcmp(b, "piped\n"), "popen r"); CHECK(p17_pclose(f) == 0, "pclose");
      f = p17_popen("exit 4", "w"); int st = p17_pclose(f); CHECK(st == 4 << 8, "pclose status %d", st); }
    { FILE *f = p17_tmpfile(); p17_fputs("tmp", f); p17_rewind(f); char b[8] = ""; CHECK(p17_fgets(b, 8, f) && !strcmp(b, "tmp"), "tmpfile"); p17_fclose(f); }
    { wchar_t w[128], x[128]; const wchar_t *fmt = L"[%5ls|%-4s|%.2ls|%3lc|%d]";
      int r1 = swprintf(w, 128, fmt, L"é€", "ab", L"ñññ", (wint_t)0x20ac, -7), r2 = p17_swprintf(x, 128, fmt, L"é€", "ab", L"ñññ", (wint_t)0x20ac, -7);
      CHECK(r1 == r2 && !wcscmp(w, x), "swprintf %d %d", r1, r2); CHECK(p17_swprintf(x, 3, L"%d", 12345) < 0, "swprintf overflow");
      int i; wchar_t s[16]; char n[32]; CHECK(p17_swscanf(L"42 héllo ab€", L"%d %ls %31[a-z€]", &i, s, n) == 3 && i == 42 && !wcscmp(s, L"héllo") && !strcmp(n, "ab€"), "swscanf");
      wchar_t *wm = NULL; size_t wn = 0; FILE *f = p17_open_wmemstream(&wm, &wn); p17_fwprintf(f, L"%ls=%d", L"é", 5); p17_fclose(f); CHECK(wn == 3 && !wcscmp(wm, L"é=5"), "wmemstream"); p17_free(wm);
      f = p17_fopen(path, "w"); p17_fputws(L"ünï\n", f); p17_fclose(f); f = p17_fopen(path, "r"); CHECK(p17_fgetws(x, 128, f) && !wcscmp(x, L"ünï\n"), "fgetws"); p17_fclose(f); }
    unlink(path); unlink(other);
    DONE();
}
