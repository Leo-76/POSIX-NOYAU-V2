#include "common.h"
int main(int argc, char **argv) {
    prog = "cksum";
    uint32_t table[256];
    for (uint32_t i = 0; i < 256; i++) {
        uint32_t c = i << 24;
        for (int k = 0; k < 8; k++) c = c & 0x80000000u ? c << 1 ^ 0x04c11db7u : c << 1;
        table[i] = c;
    }
    int skip = argc > 1 && !strcmp(argv[1], "--") ? 2 : 1;
    argv += skip; argc -= skip;
    for (int i = 0; i < argc || (!argc && !i); i++) {
        FILE *f = input(argc ? argv[i] : NULL);
        if (!f) continue;
        uint32_t crc = 0; unsigned long long len = 0; int ch;
        while ((ch = getc(f)) != EOF) crc = crc << 8 ^ table[(crc >> 24 ^ (unsigned)ch) & 255], len++;
        release(f);
        for (unsigned long long n = len; n; n >>= 8) crc = crc << 8 ^ table[(crc >> 24 ^ n) & 255];
        printf("%u %llu", (unsigned)~crc, len);
        if (argc) printf(" %s", argv[i]);
        putchar('\n');
    }
    return finish();
}
