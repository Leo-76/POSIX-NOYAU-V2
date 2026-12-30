#include "t.h"
#include "ip.h"
int main(void) {
    unsigned char h[20] = {0x45,0,0,0x73,0,0,0x40,0,0x40,0x11,0,0,0xc0,0xa8,0,1,0xc0,0xa8,0,0xc7};
    CHECK(in_cksum(h, 20) == 0xb861);
    h[10] = 0xb8; h[11] = 0x61;
    CHECK(in_cksum(h, 20) == 0);
    static struct reass r;
    CHECK(ip_reass(&r, 8, "IJKL", 4, 0) == 0);
    CHECK(ip_reass(&r, 3, "x", 1, 1) == -1);
    CHECK(ip_reass(&r, 0, "ABCDEFGH", 8, 1) == 1 && r.total == 12 && !memcmp(r.data, "ABCDEFGHIJKL", 12));
    struct rnode root = {0};
    CHECK(rt_add(&root, 0, 0, 1) == 0 && rt_add(&root, 0x0a000000, 8, 2) == 0 && rt_add(&root, 0x0a010000, 16, 3) == 0);
    CHECK(rt_lookup(&root, 0x0a010203) == 3 && rt_lookup(&root, 0x0a020203) == 2 && rt_lookup(&root, 0x08080808) == 1);
    rt_free(&root);
    return 0;
}
