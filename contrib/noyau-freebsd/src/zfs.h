/* Copy-on-write block store: checksummed block pointers, atomic commit, snapshots (ch. 10). */
#include <stdint.h>
#define Z_NBLK 256
#define Z_BSZ 64
#define Z_NOBJ 16
#define Z_NSNAP 4
struct bp { int blk; uint64_t sum; };          /* blk 0 = none */
struct tree { struct bp obj[Z_NOBJ]; };
struct pool { uint8_t disk[Z_NBLK][Z_BSZ]; struct tree live, uber, snap[Z_NSNAP]; int snapused[Z_NSNAP]; };
int z_write(struct pool *p, int obj, const void *data);   /* Z_BSZ bytes */
int z_read(const struct pool *p, const struct tree *t, int obj, void *data);
void z_commit(struct pool *p);
void z_crash(struct pool *p);                             /* drop uncommitted changes */
int z_snapshot(struct pool *p);
