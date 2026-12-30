/* compress: adaptive Lempel-Ziv (LZW) coding in the .Z format. uncompress and zcat include this file. */
#include "common.h"
#include <utime.h>
#define MAGIC1 0x1f
#define MAGIC2 0x9d
#define BLOCK_MODE 0x80
#define CLEAR 256
#define HSIZE 131101
static int maxbits = 16;
/* codes are packed least significant bit first, in groups of eight codes */
typedef struct { FILE *f; unsigned char group[20]; int nbits, width; long long count; int have, pos; } Bits;
static void put_code(Bits *b, int code) {
    for (int i = 0; i < b->width; i++, b->pos++) if (code >> i & 1) b->group[b->pos / 8] |= (unsigned char)(1 << (b->pos % 8));
    if (b->pos == b->width * 8) { fwrite(b->group, 1, (size_t)b->width, b->f); b->count += b->width; memset(b->group, 0, sizeof b->group); b->pos = 0; }
}
/* changing width (or clearing) pads the current group */
static void flush_group(Bits *b, int final) {
    if (!b->pos) return;
    size_t n = final ? (size_t)(b->pos + 7) / 8 : (size_t)b->width;
    fwrite(b->group, 1, n, b->f); b->count += (long long)n; memset(b->group, 0, sizeof b->group); b->pos = 0;
}
static int encode(FILE *in, FILE *out, long long *isize, long long *osize) {
    if (maxbits < 10) maxbits = 10;           /* 9-bit streams are read differently by existing decoders */
    static int hash_code[HSIZE], hash_key[HSIZE];
    putc(MAGIC1, out); putc(MAGIC2, out); putc(maxbits | BLOCK_MODE, out);
    Bits b = {.f = out, .width = 9};
    memset(hash_code, -1, sizeof hash_code);
    int next = 257, limit = 1 << maxbits;
    long long in_count = 1, checkpoint = 10000; double ratio = 0;
    int prefix = getc(in);
    if (prefix != EOF) {
        int c;
        while ((c = getc(in)) != EOF) {
            in_count++;
            int key = prefix << 8 | c, h = (int)(((unsigned)c << 9 ^ (unsigned)prefix) % HSIZE);
            while (hash_code[h] >= 0 && hash_key[h] != key) h = (h + 1) % HSIZE;
            if (hash_code[h] >= 0) { prefix = hash_code[h]; continue; }
            put_code(&b, prefix);
            /* the decoder widens after assigning the entry that needs the next width */
            if (next > (1 << b.width) - 1 && b.width < maxbits) { flush_group(&b, 0); b.width++; }
            if (next < limit) { hash_code[h] = next++; hash_key[h] = key; }
            else if (in_count >= checkpoint) {
                checkpoint = in_count + 10000;
                double now = (double)in_count / (double)(b.count + 3);
                if (now > ratio) ratio = now;
                else { put_code(&b, CLEAR); flush_group(&b, 0); b.width = 9; next = 257; memset(hash_code, -1, sizeof hash_code); ratio = 0; }
            }
            prefix = c;
        }
        put_code(&b, prefix);
    }
    flush_group(&b, 1);
    *isize = prefix == EOF ? 0 : in_count; *osize = b.count + 3;
    return ferror(in) || ferror(out) ? -1 : 0;
}
static int decode(FILE *in, FILE *out) {
    static unsigned short prefix[1 << 16]; static unsigned char suffix[1 << 16], stack[1 << 16];
    if (getc(in) != MAGIC1 || getc(in) != MAGIC2) return -2;
    int flags = getc(in);
    if (flags == EOF) return -2;
    int bits = flags & 0x1f, block = flags & BLOCK_MODE;
    if (bits < 9 || bits > 16) return -2;
    int width = 9, next = block ? 257 : 256, limit = 1 << bits, old = -1, first = 0;
    unsigned char group[20]; int have = 0, pos = 0;
    for (;;) {
        if (next > (1 << width) - 1 && width < bits) { width++; have = pos = 0; }
        if (pos + width > have) { have = (int)fread(group, 1, (size_t)width, in) * 8; pos = 0; if (have < width) break; }
        int code = 0;
        for (int i = 0; i < width; i++, pos++) code |= (group[pos / 8] >> (pos % 8) & 1) << i;
        if (block && code == CLEAR) { width = 9; next = 257; old = -1; have = pos = 0; continue; }
        if (old < 0) { if (code > 255) return -2; putc(code, out); old = first = code; continue; }
        int in_code = code, n = 0;
        if (code > next) return -2;
        if (code == next) { stack[n++] = (unsigned char)first; code = old; }
        while (code >= 256) { if (n >= (1 << 16) - 1) return -2; stack[n++] = suffix[code]; code = prefix[code]; }
        first = code;
        putc(first, out);
        while (n) putc(stack[--n], out);
        if (next < limit) { prefix[next] = (unsigned short)old; suffix[next] = (unsigned char)first; next++; }
        old = in_code;
    }
    return ferror(in) || ferror(out) ? -1 : 0;
}
static int force, to_stdout, verbose, unpack;
static void one(const char *name) {
    if (!name || !strcmp(name, "-") ) {
        long long a, b;
        int r = unpack ? decode(stdin, stdout) : encode(stdin, stdout, &a, &b);
        if (r) die(1, r == -2 ? "stdin: corrupt or not in compressed format" : "stdin: read or write error");
        return;
    }
    char src[PATH_MAX], dst[PATH_MAX];
    size_t n = strlen(name);
    int has = n > 2 && !strcmp(name + n - 2, ".Z");
    snprintf(src, sizeof src, "%s%s", name, unpack && !has ? ".Z" : "");
    if (!unpack && has && !to_stdout) { fprintf(stderr, "%s: %s already has .Z suffix\n", prog, name); status = 1; return; }
    if (unpack) snprintf(dst, sizeof dst, "%.*s", (int)(strlen(src) - 2), src); else snprintf(dst, sizeof dst, "%s.Z", src);
    struct stat st;
    if (stat(src, &st)) { warn(src); return; }
    if (!S_ISREG(st.st_mode)) { fprintf(stderr, "%s: %s: not a regular file\n", prog, src); status = 1; return; }
    FILE *in = fopen(src, "r");
    if (!in) { warn(src); return; }
    FILE *out = stdout;
    if (!to_stdout) {
        if (!force && !access(dst, F_OK)) {
            int ok = 0;
            if (isatty(0)) { fprintf(stderr, "%s already exists; overwrite? ", dst); int c = getchar(); ok = c == 'y'; while (c != '\n' && c != EOF) c = getchar(); }
            if (!ok) { fprintf(stderr, "%s: %s not overwritten\n", prog, dst); status = 1; fclose(in); return; }
        }
        out = fopen(dst, "w");
        if (!out) { warn(dst); fclose(in); return; }
    }
    long long isize = 0, osize = 0;
    int r = unpack ? decode(in, out) : encode(in, out, &isize, &osize);
    fclose(in);
    if (out != stdout && fclose(out)) r = -1;
    if (r) { fprintf(stderr, "%s: %s: %s\n", prog, src, r == -2 ? "corrupt or not in compressed format" : "read or write error"); status = 1; if (!to_stdout) unlink(dst); return; }
    if (to_stdout) return;
    if (!unpack && !force && osize >= isize) { unlink(dst); if (verbose) fprintf(stderr, "%s: no saving, file unchanged\n", src); status = 2; return; }
    if (chmod(dst, st.st_mode & 07777)) warn(dst);
    if (chown(dst, st.st_uid, st.st_gid) && errno != EPERM) warn(dst);
    struct utimbuf t = {st.st_atime, st.st_mtime};
    utime(dst, &t);
    if (unlink(src)) warn(src);
    if (verbose) {
        if (unpack) fprintf(stderr, "%s: replaced with %s\n", src, dst);
        else fprintf(stderr, "%s: %.2f%% compression, replaced with %s\n", src, isize ? 100.0 * (double)(isize - osize) / (double)isize : 0, dst);
    }
}
int main(int argc, char **argv) {
    const char *base = strrchr(argv[0], '/'); base = base ? base + 1 : argv[0];
    prog = base;
    if (!strcmp(base, "uncompress")) unpack = 1;
    if (!strcmp(base, "zcat")) unpack = to_stdout = 1;
    int c;
    while ((c = getopt(argc, argv, "b:cdfv")) != -1) {
        if (c == 'b') { maxbits = (int)number(optarg, "bit count"); if (maxbits < 9 || maxbits > 16) die(1, "bits must be 9 to 16"); }
        else if (c == 'c') to_stdout = 1; else if (c == 'd') unpack = 1; else if (c == 'f') force = 1; else if (c == 'v') verbose = 1; else return 1;
    }
    if (optind == argc) one(NULL);
    else for (int i = optind; i < argc; i++) one(argv[i]);
    int saved = status;
    finish();
    return saved;
}
