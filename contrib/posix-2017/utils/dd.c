/* dd: convert and copy blocks. */
#include "common.h"
#include <signal.h>
static unsigned long long full_in, part_in, full_out, part_out, truncated;
static void report(void) {
    fprintf(stderr, "%llu+%llu records in\n%llu+%llu records out\n", full_in, part_in, full_out, part_out);
    if (truncated) fprintf(stderr, "%llu truncated record%s\n", truncated, truncated == 1 ? "" : "s");
}
static void interrupted(int s) { report(); signal(s, SIG_DFL); raise(s); }
static long long size_value(const char *s) {
    long long total = 1;
    for (;;) {
        char *e;
        if (!isdigit((unsigned char)*s)) die(1, "invalid number: %s", s);
        long long v = strtoll(s, &e, 10);
        if (*e == 'k') v *= 1024, e++; else if (*e == 'b') v *= 512, e++;
        total *= v;
        if (*e != 'x') { if (*e) die(1, "invalid number: %s", s); return total; }
        s = e + 1;
    }
}
/* EBCDIC code for each ASCII code, as tabulated by POSIX */
static const unsigned char ebcdic[128] = {
    0,1,2,3,55,45,46,47,22,5,37,11,12,13,14,15,16,17,18,19,60,61,50,38,24,25,63,39,28,29,30,31,
    64,90,127,123,91,108,80,125,77,93,92,78,107,96,75,97,240,241,242,243,244,245,246,247,248,249,122,94,76,126,110,111,
    124,193,194,195,196,197,198,199,200,201,209,210,211,212,213,214,215,216,217,226,227,228,229,230,231,232,233,173,224,189,154,109,
    121,129,130,131,132,133,134,135,136,137,145,146,147,148,149,150,151,152,153,162,163,164,165,166,167,168,169,192,79,208,95,7};
static int out_fd = 1;
static unsigned char *obuf; static size_t obs = 512, ofill;
static int noerror_, sync_, swab_, lcase, ucase, block_, unblock_;
static void write_block(const unsigned char *p, size_t n) {
    size_t done = 0;
    while (done < n) {
        ssize_t w = write(out_fd, p + done, n - done);
        if (w < 0) { if (errno == EINTR) continue; warn("write"); report(); exit(1); }
        done += (size_t)w;
    }
    if (n == obs) full_out++; else part_out++;
}
static void output(const unsigned char *p, size_t n) {
    while (n) {
        size_t k = obs - ofill < n ? obs - ofill : n;
        memcpy(obuf + ofill, p, k); ofill += k; p += k; n -= k;
        if (ofill == obs) write_block(obuf, obs), ofill = 0;
    }
}
int main(int argc, char **argv) {
    prog = "dd";
    const char *ifile = NULL, *ofile = NULL, *table = NULL;
    long long ibs = 512, bs = 0, cbs = 0, skip = 0, seek = 0, count = -1;
    int notrunc = 0;
    for (int i = 1; i < argc; i++) {
        char *eq = strchr(argv[i], '=');
        if (!eq) die(1, "invalid operand: %s", argv[i]);
        const char *v = eq + 1;
        size_t k = (size_t)(eq - argv[i]);
#define IS(name) (k == strlen(name) && !strncmp(argv[i], name, k))
        if (IS("if")) ifile = v; else if (IS("of")) ofile = v;
        else if (IS("ibs")) ibs = size_value(v); else if (IS("obs")) obs = (size_t)size_value(v);
        else if (IS("bs")) bs = size_value(v); else if (IS("cbs")) cbs = size_value(v);
        else if (IS("skip")) skip = size_value(v); else if (IS("seek")) seek = size_value(v);
        else if (IS("count")) count = size_value(v);
        else if (IS("conv")) {
            char *list = xstrdup(v);
            for (char *t = strtok(list, ","); t; t = strtok(NULL, ",")) {
                if (!strcmp(t, "ascii") || !strcmp(t, "ebcdic") || !strcmp(t, "ibm")) table = t;
                else if (!strcmp(t, "block")) block_ = 1; else if (!strcmp(t, "unblock")) unblock_ = 1;
                else if (!strcmp(t, "lcase")) lcase = 1; else if (!strcmp(t, "ucase")) ucase = 1;
                else if (!strcmp(t, "swab")) swab_ = 1; else if (!strcmp(t, "noerror")) noerror_ = 1;
                else if (!strcmp(t, "notrunc")) notrunc = 1; else if (!strcmp(t, "sync")) sync_ = 1;
                else die(1, "invalid conversion: %s", t);
            }
        } else die(1, "invalid operand: %s", argv[i]);
    }
    if (bs) ibs = bs, obs = (size_t)bs;
    if (ibs < 1 || !obs) die(1, "invalid block size");
    if (table) { if (!strcmp(table, "ascii")) unblock_ = cbs > 0; else block_ = cbs > 0; }
    if ((block_ || unblock_) && cbs < 1) block_ = unblock_ = 0;
    int in_fd = 0;
    if (ifile && (in_fd = open(ifile, O_RDONLY)) < 0) die(1, "%s: %s", ifile, strerror(errno));
    if (ofile) {
        out_fd = open(ofile, O_WRONLY | O_CREAT | (!notrunc && !seek ? O_TRUNC : 0), 0666);
        if (out_fd < 0) die(1, "%s: %s", ofile, strerror(errno));
        if (!notrunc && seek && ftruncate(out_fd, seek * (long long)obs)) {}
    }
    unsigned char *ib = xrealloc(NULL, (size_t)ibs + 1), *rec = xrealloc(NULL, (size_t)(cbs > 0 ? cbs : 1));
    obuf = xrealloc(NULL, obs);
    if (skip && lseek(in_fd, skip * ibs, SEEK_CUR) < 0)
        for (long long i = 0; i < skip; i++) if (read(in_fd, ib, (size_t)ibs) <= 0) break;
    if (seek && lseek(out_fd, seek * (long long)obs, SEEK_CUR) < 0) die(1, "cannot seek");
    signal(SIGINT, interrupted);
    long long rlen = 0; int overflow = 0;
    for (long long blocks = 0; count < 0 || blocks < count; blocks++) {
        ssize_t n = read(in_fd, ib, (size_t)ibs);
        if (n < 0) {
            warn("read");
            if (!noerror_) { report(); return 1; }
            report();
            if (lseek(in_fd, ibs, SEEK_CUR) < 0) {}
            if (!sync_) continue;
            n = 0;
        } else if (!n) break;
        if (n == ibs) full_in++; else part_in++;
        if (sync_ && n < ibs) { memset(ib + n, block_ || unblock_ ? ' ' : 0, (size_t)(ibs - n)); n = ibs; }
        if (swab_) for (ssize_t i = 0; i + 1 < n; i += 2) { unsigned char t = ib[i]; ib[i] = ib[i + 1]; ib[i + 1] = t; }
        if (table && !strcmp(table, "ascii"))
            for (ssize_t i = 0; i < n; i++) { int c = 0; while (c < 128 && ebcdic[c] != ib[i]) c++; ib[i] = (unsigned char)(c < 128 ? c : ib[i]); }
        for (ssize_t i = 0; i < n; i++) {
            if (lcase) ib[i] = (unsigned char)tolower(ib[i]);
            if (ucase) ib[i] = (unsigned char)toupper(ib[i]);
        }
        int to_ebcdic = table && strcmp(table, "ascii");
#define TRANS(c) (to_ebcdic && (c) < 128 ? ebcdic[c] : (c))
        if (block_) {
            for (ssize_t i = 0; i < n; i++) {
                if (ib[i] == '\n') {
                    while (rlen < cbs) rec[rlen++] = ' ';
                    for (long long k = 0; k < cbs; k++) rec[k] = TRANS(rec[k]);
                    output(rec, (size_t)cbs); rlen = 0; overflow = 0;
                } else if (rlen < cbs) rec[rlen++] = ib[i];
                else if (!overflow) truncated++, overflow = 1;
            }
        } else if (unblock_) {
            for (ssize_t i = 0; i < n; i++) {
                rec[rlen++] = ib[i];
                if (rlen == cbs) { while (rlen && rec[rlen - 1] == ' ') rlen--; output(rec, (size_t)rlen); output((const unsigned char *)"\n", 1); rlen = 0; }
            }
        } else {
            for (ssize_t i = 0; to_ebcdic && i < n; i++) ib[i] = TRANS(ib[i]);
            if (bs && !table && !swab_ && !lcase && !ucase) write_block(ib, (size_t)n);   /* bs= keeps input blocks */
            else output(ib, (size_t)n);
        }
    }
    if (rlen && block_) { while (rlen < cbs) rec[rlen++] = ' '; for (long long k = 0; k < cbs; k++) rec[k] = table && strcmp(table, "ascii") && rec[k] < 128 ? ebcdic[rec[k]] : rec[k]; output(rec, (size_t)cbs); }
    else if (rlen && unblock_) { while (rlen && rec[rlen - 1] == ' ') rlen--; output(rec, (size_t)rlen); output((const unsigned char *)"\n", 1); }
    if (ofill) write_block(obuf, ofill);
    if (close(out_fd)) { warn("close"); status = 1; }
    report();
    return status;
}
