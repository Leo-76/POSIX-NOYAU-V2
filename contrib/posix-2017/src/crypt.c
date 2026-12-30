/* crypt (traditional DES scheme), setkey and encrypt. */
#include <errno.h>
#include <stdint.h>
#include <string.h>
#include <crypt.h>
#include <stdlib.h>
#include <unistd.h>
static const uint8_t IP[64] = {58,50,42,34,26,18,10,2,60,52,44,36,28,20,12,4,62,54,46,38,30,22,14,6,64,56,48,40,32,24,16,8,
    57,49,41,33,25,17,9,1,59,51,43,35,27,19,11,3,61,53,45,37,29,21,13,5,63,55,47,39,31,23,15,7};
static const uint8_t E[48] = {32,1,2,3,4,5,4,5,6,7,8,9,8,9,10,11,12,13,12,13,14,15,16,17,16,17,18,19,20,21,20,21,22,23,24,25,24,25,26,27,28,29,28,29,30,31,32,1};
static const uint8_t P[32] = {16,7,20,21,29,12,28,17,1,15,23,26,5,18,31,10,2,8,24,14,32,27,3,9,19,13,30,6,22,11,4,25};
static const uint8_t PC1[56] = {57,49,41,33,25,17,9,1,58,50,42,34,26,18,10,2,59,51,43,35,27,19,11,3,60,52,44,36,
    63,55,47,39,31,23,15,7,62,54,46,38,30,22,14,6,61,53,45,37,29,21,13,5,28,20,12,4};
static const uint8_t PC2[48] = {14,17,11,24,1,5,3,28,15,6,21,10,23,19,12,4,26,8,16,7,27,20,13,2,41,52,31,37,47,55,30,40,51,45,33,48,44,49,39,56,34,53,46,42,50,36,29,32};
static const uint8_t SHIFTS[16] = {1,1,2,2,2,2,2,2,1,2,2,2,2,2,2,1};
static const uint8_t S[8][64] = {
    {14,4,13,1,2,15,11,8,3,10,6,12,5,9,0,7,0,15,7,4,14,2,13,1,10,6,12,11,9,5,3,8,4,1,14,8,13,6,2,11,15,12,9,7,3,10,5,0,15,12,8,2,4,9,1,7,5,11,3,14,10,0,6,13},
    {15,1,8,14,6,11,3,4,9,7,2,13,12,0,5,10,3,13,4,7,15,2,8,14,12,0,1,10,6,9,11,5,0,14,7,11,10,4,13,1,5,8,12,6,9,3,2,15,13,8,10,1,3,15,4,2,11,6,7,12,0,5,14,9},
    {10,0,9,14,6,3,15,5,1,13,12,7,11,4,2,8,13,7,0,9,3,4,6,10,2,8,5,14,12,11,15,1,13,6,4,9,8,15,3,0,11,1,2,12,5,10,14,7,1,10,13,0,6,9,8,7,4,15,14,3,11,5,2,12},
    {7,13,14,3,0,6,9,10,1,2,8,5,11,12,4,15,13,8,11,5,6,15,0,3,4,7,2,12,1,10,14,9,10,6,9,0,12,11,7,13,15,1,3,14,5,2,8,4,3,15,0,6,10,1,13,8,9,4,5,11,12,7,2,14},
    {2,12,4,1,7,10,11,6,8,5,3,15,13,0,14,9,14,11,2,12,4,7,13,1,5,0,15,10,3,9,8,6,4,2,1,11,10,13,7,8,15,9,12,5,6,3,0,14,11,8,12,7,1,14,2,13,6,15,0,9,10,4,5,3},
    {12,1,10,15,9,2,6,8,0,13,3,4,14,7,5,11,10,15,4,2,7,12,9,5,6,1,13,14,0,11,3,8,9,14,15,5,2,8,12,3,7,0,4,10,1,13,11,6,4,3,2,12,9,5,15,10,11,14,1,7,6,0,8,13},
    {4,11,2,14,15,0,8,13,3,12,9,7,5,10,6,1,13,0,11,7,4,9,1,10,14,3,5,12,2,15,8,6,1,4,11,13,12,3,7,14,10,15,6,8,0,5,9,2,6,11,13,8,1,4,10,7,9,5,0,15,14,2,3,12},
    {13,2,8,4,6,15,11,1,10,9,3,14,5,0,12,7,1,15,13,8,10,3,7,4,12,5,6,11,0,14,9,2,7,11,4,1,9,12,14,2,0,6,10,13,15,3,5,8,2,1,14,7,4,10,8,13,15,12,9,0,3,5,6,11}};
/* blocks are arrays of one bit per byte */
static void schedule(const uint8_t key[64], uint8_t ks[16][48]) {
    uint8_t cd[56];
    for (int i = 0; i < 56; i++) cd[i] = key[PC1[i] - 1];
    for (int r = 0; r < 16; r++) {
        for (int s = 0; s < SHIFTS[r]; s++) {
            uint8_t c = cd[0], d = cd[28];
            memmove(cd, cd + 1, 27); memmove(cd + 28, cd + 29, 27);
            cd[27] = c; cd[55] = d;
        }
        for (int i = 0; i < 48; i++) ks[r][i] = cd[PC2[i] - 1];
    }
}
static void des(uint8_t block[64], uint8_t ks[16][48], int decrypt, unsigned salt) {
    uint8_t e[48], lr[64], *l = lr, *r = lr + 32;
    memcpy(e, E, 48);
    for (int i = 0; i < 12; i++) if (salt >> i & 1) { uint8_t t = e[i]; e[i] = e[i + 24]; e[i + 24] = t; }
    for (int i = 0; i < 64; i++) lr[i] = block[IP[i] - 1];
    uint8_t left[32], right[32];
    memcpy(left, l, 32); memcpy(right, r, 32);
    for (int round = 0; round < 16; round++) {
        const uint8_t *k = ks[decrypt ? 15 - round : round];
        uint8_t x[48], f[32], next[32];
        for (int i = 0; i < 48; i++) x[i] = right[e[i] - 1] ^ k[i];
        for (int b = 0; b < 8; b++) {
            const uint8_t *p = x + 6 * b;
            int v = S[b][(p[0] << 5) | (p[5] << 4) | (p[1] << 3) | (p[2] << 2) | (p[3] << 1) | p[4]];
            for (int i = 0; i < 4; i++) f[4 * b + i] = (uint8_t)(v >> (3 - i) & 1);
        }
        for (int i = 0; i < 32; i++) next[i] = left[i] ^ f[P[i] - 1];
        memcpy(left, right, 32); memcpy(right, next, 32);
    }
    uint8_t pre[64];
    memcpy(pre, right, 32); memcpy(pre + 32, left, 32);
    for (int i = 0; i < 64; i++) block[IP[i] - 1] = pre[i];      /* inverse of the initial permutation */
}
static int salt_value(char c) {
    if (c >= '.' && c <= '9') return c - '.';
    if (c >= 'A' && c <= 'Z') return c - 'A' + 12;
    if (c >= 'a' && c <= 'z') return c - 'a' + 38;
    return -1;
}
char *crypt(const char *pw, const char *salt) {
    static char out[14];
    int s0 = salt_value(salt[0]), s1 = s0 < 0 ? -1 : salt_value(salt[1]);
    if (s1 < 0) { errno = EINVAL; return NULL; }        /* only the traditional two-character salt */
    uint8_t key[64] = {0}, ks[16][48], block[64] = {0};
    for (int i = 0; i < 8 && pw[i]; i++) for (int b = 0; b < 7; b++) key[8 * i + b] = (uint8_t)((unsigned char)pw[i] >> (6 - b) & 1);
    schedule(key, ks);
    for (int i = 0; i < 25; i++) des(block, ks, 0, (unsigned)(s0 | s1 << 6));
    out[0] = salt[0]; out[1] = salt[1];
    for (int i = 0; i < 11; i++) {
        int v = 0;
        for (int b = 0; b < 6; b++) { int k = 6 * i + b; v = v << 1 | (k < 64 ? block[k] : 0); }
        out[2 + i] = "./0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz"[v];
    }
    out[13] = 0;
    memset(key, 0, sizeof key); memset(ks, 0, sizeof ks);
    return out;
}
static uint8_t current[16][48];
void setkey(const char *key) {
    uint8_t k[64];
    for (int i = 0; i < 64; i++) k[i] = (uint8_t)(key[i] & 1);
    schedule(k, current);
}
void encrypt(char block[64], int decrypt) {
    uint8_t b[64];
    for (int i = 0; i < 64; i++) b[i] = (uint8_t)(block[i] & 1);
    des(b, current, decrypt, 0);
    memcpy(block, b, 64);
}
