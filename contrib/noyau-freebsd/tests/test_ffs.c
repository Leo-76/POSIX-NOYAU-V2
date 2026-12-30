#include "t.h"
#include "ffs.h"
static struct fs f, g;
static unsigned char in[400000], out[400000];
int main(void) {
    fs_mkfs(&f);
    size_t empty = fs_freeblocks(&f);
    int d = fs_create(&f, FS_ROOT, "etc", FT_DIR), a = fs_create(&f, d, "motd", FT_FILE);
    CHECK(d > 0 && a > 0 && fs_lookup(&f, "/etc/motd") == a && fs_lookup(&f, "/nope") == -1);
    CHECK(fs_create(&f, d, "motd", FT_FILE) == -1 && fs_create(&f, d, "..", FT_DIR) == -1);
    CHECK(fs_write(&f, d, 0, "x", 1) == -1);

    /* double indirect */
    for (size_t i = 0; i < sizeof in; i++) in[i] = (unsigned char)(i * 7 + i / 511);
    CHECK(fs_write(&f, a, 0, in, sizeof in) == (long)sizeof in);
    CHECK(fs_read(&f, a, 0, out, sizeof out) == (long)sizeof out && !memcmp(in, out, sizeof in));
    CHECK(fs_fsck(&f) == 0);
    CHECK(fs_truncate(&f, a, 1000) == 0 && fs_truncate(&f, a, 3000) == 0);
    CHECK(fs_read(&f, a, 0, out, sizeof out) == 3000 && !memcmp(in, out, 1000) && !out[1000] && !out[2999]);
    CHECK(fs_fsck(&f) == 0);

    /* links and rename */
    int sub = fs_create(&f, d, "sub", FT_DIR);
    CHECK(fs_link(&f, a, FS_ROOT, "alias") == 0 && f.ino[a].nlink == 2);
    CHECK(fs_link(&f, d, FS_ROOT, "bad") == -1);
    CHECK(fs_rename(&f, FS_ROOT, "etc", sub, "loop") == -1);
    CHECK(fs_rename(&f, d, "motd", sub, "m2") == 0 && fs_lookup(&f, "/etc/sub/m2") == a);
    CHECK(fs_unlink(&f, FS_ROOT, "alias") == 0 && f.ino[a].nlink == 1);
    int b = fs_create(&f, d, "new", FT_FILE);
    CHECK(fs_write(&f, b, 0, "fresh", 5) == 5);
    CHECK(fs_rename(&f, d, "new", sub, "m2") == 0 && fs_lookup(&f, "/etc/sub/m2") == b && !f.ino[a].type);
    CHECK(fs_fsck(&f) == 0);

    /* image round trip */
    CHECK(fs_save(&f, "build/fs.img") == 0 && fs_load(&g, "build/fs.img") == 0);
    CHECK(!memcmp(&f, &g, sizeof f));
    CHECK(fs_load(&g, "build/absent.img") == -1);

    /* damage, then repair */
    f.ino[40] = (struct inode){.type = FT_FILE, .nlink = 1};     /* orphan */
    f.ino[b].nlink = 9;
    f.ino[b].db[1] = f.ino[b].db[0];                             /* shared block */
    f.ino[b].db[2] = 60000;                                      /* out of range */
    f.bmap[1999] = 1;                                            /* leaked block */
    CHECK(fs_fsck(&f) > 0 && fs_fsck(&f) == 0);
    CHECK(!f.ino[40].type && f.ino[b].nlink == 1 && !f.ino[b].db[1] && !f.ino[b].db[2] && !f.bmap[1999]);
    CHECK(fs_read(&f, b, 0, out, 10) == 5 && !memcmp(out, "fresh", 5));

    /* everything can be removed and no block leaks */
    CHECK(fs_unlink(&f, FS_ROOT, "etc") == -1);
    CHECK(fs_unlink(&f, sub, "m2") == 0 && fs_unlink(&f, d, "sub") == 0 && fs_unlink(&f, FS_ROOT, "etc") == 0);
    CHECK(fs_truncate(&f, FS_ROOT, 0) == -1);
    CHECK(fs_freeblocks(&f) == empty - 1);                       /* root keeps its block */

    /* random corruption must never crash fsck, and one pass must be enough */
    uint32_t r = 7;
    for (int round = 0; round < 300; round++) {
        fs_mkfs(&f);
        int x = fs_create(&f, FS_ROOT, "d", FT_DIR), y = fs_create(&f, x, "f", FT_FILE);
        fs_write(&f, y, 0, in, 150000);
        for (int k = 0; k < 40; k++) {
            r = r * 1103515245u + 12345u;
            size_t at = (r >> 8) % (k % 2 ? sizeof f : sizeof f.bmap + sizeof f.ino);
            ((unsigned char *)&f)[at] ^= (unsigned char)(r >> 3);
        }
        fs_fsck(&f);
        CHECK(fs_fsck(&f) == 0);
    }
    return 0;
}
