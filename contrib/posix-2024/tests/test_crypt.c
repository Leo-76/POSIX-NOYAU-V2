/* crypt, setkey and encrypt, with openssl as the reference. */
#include "px_crypt.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static long checks, failures;

#define CHECK(cond) do { \
    checks++; \
    if (!(cond) && failures++ < 20) \
        printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
} while (0)

static void unpack(uint64_t v, char bits[64])
{
    for (int i = 0; i < 64; i++)
        bits[i] = (char)(v >> (63 - i) & 1);
}

static uint64_t des(uint64_t key, uint64_t block, int decrypt)
{
    char k[64], b[64];
    uint64_t r = 0;

    unpack(key, k);
    unpack(block, b);
    px_setkey(k);
    px_encrypt(b, decrypt);
    for (int i = 0; i < 64; i++)
        r = r << 1 | (unsigned)b[i];
    return r;
}

/* first line of a command's output, or 0 if it failed */
static int output(const char *cmd, char *out, int size)
{
    FILE *p = popen(cmd, "r");
    int ok;

    if (p == NULL)
        return 0;
    ok = fgets(out, size, p) != NULL;
    if (ok)
        out[strcspn(out, "\n")] = '\0';
    return pclose(p) == 0 && ok;
}

static uint64_t random64(void)
{
    return (uint64_t)rand() << 42 ^ (uint64_t)rand() << 21 ^ (uint64_t)rand();
}

int main(void)
{
    char cmd[512], out[256];
    int compared = 0;

    srand(5);
    CHECK(des(0x133457799BBCDFF1ULL, 0x0123456789ABCDEFULL, 0) == 0x85E813540F0AB405ULL);
    CHECK(des(0x133457799BBCDFF1ULL, 0x85E813540F0AB405ULL, 1) == 0x0123456789ABCDEFULL);
    for (int i = 0; i < 1000; i++) {
        uint64_t key = random64(), block = random64();
        CHECK(des(key, des(key, block, 0), 1) == block);
    }
    for (int i = 0; i < 60; i++) {
        unsigned long long key = random64(), block = random64(), want;
        snprintf(cmd, sizeof cmd, "printf '%%016x' %llu | xxd -r -p | openssl enc -des-ecb -nopad -K %016llx "
                 "-provider legacy -provider default 2>/dev/null | xxd -p", block, key);
        if (!output(cmd, out, sizeof out) || sscanf(out, "%llx", &want) != 1)
            break;
        CHECK(des(key, block, 0) == want);
        compared++;
    }

    for (int i = 0; i < 80; i++) {
        static const char set[] = "abcdefghijklmnopqrstuvwxyzABCDEF0123456789./";
        char key[200] = "", salt[24] = "", full[32];
        int klen = i < 4 ? i * 64 + 1 : 1 + rand() % 150, slen = 1 + rand() % 18;
        for (int j = 0; j < klen; j++)
            key[j] = set[rand() % (sizeof set - 1)];
        for (int j = 0; j < slen; j++)
            salt[j] = set[rand() % (sizeof set - 1)];
        snprintf(cmd, sizeof cmd, "openssl passwd -6 -salt '%s' '%s'", salt, key);
        if (!output(cmd, out, sizeof out))
            break;
        snprintf(full, sizeof full, "$6$%s", salt);
        char *mine = px_crypt(key, full);
        CHECK(mine != NULL && strcmp(mine, out) == 0);
        /* a stored hash serves as the salt when checking a password */
        CHECK(strcmp(px_crypt(key, out), out) == 0);
        compared++;
    }
    CHECK(strcmp(px_crypt("Hello world!", "$6$rounds=10000$saltstringsaltstring"),
                 "$6$rounds=10000$saltstringsaltst$OW1/O6BYHV6BcXZu8QVeXbDWra3Oeqh0sbHbbMCVNSnCM/UrjmM0Dp8vOuZeHBy/"
                 "YTBmSK6H9qs/y3RnOaw5v.") == 0);
    CHECK(px_crypt("x", "ab") == NULL);
    printf("test_crypt: %d values compared with openssl\n", compared);
    printf("%ld checks, %ld failures\n", checks, failures);
    return failures != 0;
}
