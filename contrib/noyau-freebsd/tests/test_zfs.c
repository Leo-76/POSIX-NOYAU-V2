#include "t.h"
#include "zfs.h"
int main(void) {
    static struct pool p; char a[Z_BSZ] = "one", b[Z_BSZ] = "two", r[Z_BSZ];
    CHECK(z_write(&p, 0, a) == 0); z_commit(&p);
    int s = z_snapshot(&p);
    CHECK(z_write(&p, 0, b) == 0); z_crash(&p);
    CHECK(z_read(&p, &p.live, 0, r) == 0 && !strcmp(r, "one"));
    CHECK(z_write(&p, 0, b) == 0); z_commit(&p);
    for (int i = 0; i < 600; i++) CHECK(z_write(&p, 1, a) == 0);
    CHECK(z_read(&p, &p.snap[s], 0, r) == 0 && !strcmp(r, "one"));
    CHECK(z_read(&p, &p.live, 0, r) == 0 && !strcmp(r, "two"));
    p.disk[p.live.obj[0].blk][1] ^= 1;
    CHECK(z_read(&p, &p.live, 0, r) == -2);
    return 0;
}
