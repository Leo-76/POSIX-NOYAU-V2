/* Small FFS-like filesystem on a memory disk (ch. 9): cylinder groups, direct, indirect and
 * double-indirect blocks, hard links, rename, truncate, fsck, image files. */
#include <stddef.h>
#include <stdint.h>
#define FS_BSZ 512
#define FS_NBLK 2048
#define FS_NINO 64
#define FS_NCG 8
#define FS_NDIR 10
#define FS_NIND (FS_BSZ / 2)
#define FS_NAMEMAX 29
struct inode { uint16_t type, nlink; uint32_t size; uint16_t db[FS_NDIR], ib, dib; };
struct fs { uint8_t bmap[FS_NBLK]; struct inode ino[FS_NINO]; uint8_t blk[FS_NBLK][FS_BSZ]; };
enum { FT_FREE, FT_FILE, FT_DIR };
#define FS_ROOT 1
void fs_mkfs(struct fs *f);
int fs_create(struct fs *f, int dir, const char *name, int type);   /* inode or -1 */
int fs_lookup(const struct fs *f, const char *path);                /* inode or -1 */
int fs_link(struct fs *f, int ino, int dir, const char *name);      /* files only */
int fs_unlink(struct fs *f, int dir, const char *name);
int fs_rename(struct fs *f, int sdir, const char *sname, int ddir, const char *dname);
int fs_truncate(struct fs *f, int ino, size_t size);
long fs_write(struct fs *f, int ino, size_t off, const void *buf, size_t n);
long fs_read(const struct fs *f, int ino, size_t off, void *buf, size_t n);
size_t fs_freeblocks(const struct fs *f);
int fs_fsck(struct fs *f);                                          /* number of repairs */
int fs_save(const struct fs *f, const char *path);
int fs_load(struct fs *f, const char *path);                        /* runs fsck */
