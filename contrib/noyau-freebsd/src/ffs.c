#include <stdio.h>
#include <string.h>
#include "ffs.h"
struct dirent_ { uint16_t ino; char name[FS_NAMEMAX + 1]; };
#define MAXSIZE ((size_t)(FS_NDIR + FS_NIND + (size_t)FS_NIND * FS_NIND) * FS_BSZ)

static uint16_t get16(const struct fs *f, int b, size_t i) { uint16_t v; memcpy(&v, f->blk[b] + 2 * i, 2); return v; }
static void set16(struct fs *f, int b, size_t i, uint16_t v) { memcpy(f->blk[b] + 2 * i, &v, 2); }
static int valid(int i) { return i > 0 && i < FS_NINO; }
static int isdir(const struct fs *f, int i) { return valid(i) && f->ino[i].type == FT_DIR; }

/* Allocate near the inode's cylinder group, then spill into the following ones. */
static uint16_t balloc(struct fs *f, int ino) {
    int start = (ino % FS_NCG) * (FS_NBLK / FS_NCG);
    for (int k = 0; k < FS_NBLK; k++) {
        int i = (start + k) % FS_NBLK;
        if (i && !f->bmap[i]) { f->bmap[i] = 1; memset(f->blk[i], 0, FS_BSZ); return (uint16_t)i; }
    }
    return 0;
}
static uint16_t slot(struct fs *f, int tbl, size_t i, int ino, int alloc) {
    uint16_t b = get16(f, tbl, i);
    if (!b && alloc && (b = balloc(f, ino))) set16(f, tbl, i, b);
    return b;
}
/* Physical block of file block n; 0 = hole or out of space. */
static uint16_t bmap(struct fs *f, struct inode *ip, int ino, size_t n, int alloc) {
    if (n < FS_NDIR) {
        if (!ip->db[n] && alloc) ip->db[n] = balloc(f, ino);
        return ip->db[n];
    }
    n -= FS_NDIR;
    if (n < FS_NIND) {
        if (!ip->ib && (!alloc || !(ip->ib = balloc(f, ino)))) return 0;
        return slot(f, ip->ib, n, ino, alloc);
    }
    n -= FS_NIND;
    if (!ip->dib && (!alloc || !(ip->dib = balloc(f, ino)))) return 0;
    uint16_t l1 = slot(f, ip->dib, n / FS_NIND, ino, alloc);
    return l1 ? slot(f, l1, n % FS_NIND, ino, alloc) : 0;
}
static long iwrite(struct fs *f, int i, size_t off, const void *buf, size_t n) {
    if (off > MAXSIZE || n > MAXSIZE - off) return -1;
    struct inode *ip = &f->ino[i];
    size_t done = 0;
    while (done < n) {
        size_t at = off + done, o = at % FS_BSZ, k = FS_BSZ - o;
        if (k > n - done) k = n - done;
        uint16_t b = bmap(f, ip, i, at / FS_BSZ, 1);
        if (!b) break;
        memcpy(f->blk[b] + o, (const uint8_t *)buf + done, k);
        done += k;
    }
    if (done && off + done > ip->size) ip->size = (uint32_t)(off + done);
    return done || !n ? (long)done : -1;
}
long fs_write(struct fs *f, int i, size_t off, const void *buf, size_t n) {
    return valid(i) && f->ino[i].type == FT_FILE ? iwrite(f, i, off, buf, n) : -1;
}
long fs_read(const struct fs *f, int i, size_t off, void *buf, size_t n) {
    if (!valid(i) || !f->ino[i].type) return -1;
    struct inode ip = f->ino[i];
    if (off >= ip.size) return 0;
    if (n > ip.size - off) n = ip.size - off;
    for (size_t done = 0, k; done < n; done += k) {
        size_t at = off + done, o = at % FS_BSZ;
        k = FS_BSZ - o;
        if (k > n - done) k = n - done;
        uint16_t b = bmap((struct fs *)f, &ip, i, at / FS_BSZ, 0);   /* alloc=0: no mutation */
        if (b) memcpy((uint8_t *)buf + done, f->blk[b] + o, k);
        else memset((uint8_t *)buf + done, 0, k);
    }
    return (long)n;
}
static int readent(const struct fs *f, int dir, size_t off, struct dirent_ *d) {
    return fs_read(f, dir, off, d, sizeof *d) == (long)sizeof *d;
}
/* Offset of the entry called name (NULL: first empty slot), or -1. */
static long dfind(const struct fs *f, int dir, const char *name, struct dirent_ *d) {
    for (size_t off = 0; readent(f, dir, off, d); off += sizeof *d)
        if (name ? d->ino && !strcmp(d->name, name) : !d->ino) return (long)off;
    return -1;
}
static int goodname(const char *s) {
    size_t n = strlen(s);
    return n && n <= FS_NAMEMAX && !strchr(s, '/') && strcmp(s, ".") && strcmp(s, "..");
}
static int addent(struct fs *f, int dir, const char *name, int ino) {
    struct dirent_ d;
    long off = dfind(f, dir, NULL, &d);
    if (off < 0) off = (long)f->ino[dir].size;
    memset(&d, 0, sizeof d);
    d.ino = (uint16_t)ino;
    memcpy(d.name, name, strlen(name));
    return iwrite(f, dir, (size_t)off, &d, sizeof d) == (long)sizeof d ? 0 : -1;
}
static void setent(struct fs *f, int dir, long off, uint16_t ino) {
    struct dirent_ d;
    readent(f, dir, (size_t)off, &d);
    d.ino = ino;
    if (!ino) memset(d.name, 0, sizeof d.name);
    iwrite(f, dir, (size_t)off, &d, sizeof d);
}
void fs_mkfs(struct fs *f) {
    memset(f, 0, sizeof *f);
    f->bmap[0] = 1;
    f->ino[FS_ROOT] = (struct inode){.type = FT_DIR, .nlink = 1};
}
int fs_create(struct fs *f, int dir, const char *name, int type) {
    struct dirent_ d;
    if (!isdir(f, dir) || !goodname(name) || (type != FT_FILE && type != FT_DIR) || dfind(f, dir, name, &d) >= 0) return -1;
    int i = FS_ROOT + 1;
    while (i < FS_NINO && f->ino[i].type) i++;
    if (i == FS_NINO) return -1;
    f->ino[i] = (struct inode){.type = (uint16_t)type, .nlink = 1};
    if (addent(f, dir, name, i)) { f->ino[i].type = FT_FREE; return -1; }
    return i;
}
int fs_lookup(const struct fs *f, const char *path) {
    int i = FS_ROOT;
    while (*path) {
        while (*path == '/') path++;
        if (!*path) break;
        char part[FS_NAMEMAX + 1];
        size_t n = strcspn(path, "/");
        if (n > FS_NAMEMAX || !isdir(f, i)) return -1;
        memcpy(part, path, n); part[n] = 0;
        struct dirent_ d;
        if (dfind(f, i, part, &d) < 0) return -1;
        i = d.ino;
        path += n;
    }
    return i;
}
/* Free every block from file block `keep` onwards; returns nonzero if the table is now empty. */
static void drop(struct fs *f, uint16_t *p) { if (*p) { f->bmap[*p] = 0; *p = 0; } }
static int trim(struct fs *f, int tbl, size_t keep) {
    int used = 0;
    for (size_t i = 0; i < FS_NIND; i++) {
        uint16_t b = get16(f, tbl, i);
        if (b && i >= keep) { f->bmap[b] = 0; set16(f, tbl, i, 0); }
        else used |= b != 0;
    }
    return !used;
}
static void shrink(struct fs *f, struct inode *ip, size_t keep) {
    for (size_t i = keep; i < FS_NDIR; i++) drop(f, &ip->db[i]);
    size_t k = keep > FS_NDIR ? keep - FS_NDIR : 0;
    if (ip->ib && trim(f, ip->ib, k)) drop(f, &ip->ib);
    k = k > FS_NIND ? k - FS_NIND : 0;
    if (!ip->dib) return;
    int used = 0;
    for (size_t i = 0; i < FS_NIND; i++) {
        uint16_t l1 = get16(f, ip->dib, i);
        if (!l1) continue;
        size_t base = i * FS_NIND, sub = k > base ? k - base : 0;
        if (sub < FS_NIND && trim(f, l1, sub)) { f->bmap[l1] = 0; set16(f, ip->dib, i, 0); }
        else used = 1;
    }
    if (!used) drop(f, &ip->dib);
}
int fs_truncate(struct fs *f, int i, size_t size) {
    if (!valid(i) || f->ino[i].type != FT_FILE || size > MAXSIZE) return -1;
    struct inode *ip = &f->ino[i];
    if (size < ip->size) {
        shrink(f, ip, (size + FS_BSZ - 1) / FS_BSZ);
        uint16_t b = size % FS_BSZ ? bmap(f, ip, i, size / FS_BSZ, 0) : 0;
        if (b) memset(f->blk[b] + size % FS_BSZ, 0, FS_BSZ - size % FS_BSZ);
    }
    ip->size = (uint32_t)size;
    return 0;
}
static int isempty(const struct fs *f, int dir) {
    struct dirent_ d;
    for (size_t o = 0; readent(f, dir, o, &d); o += sizeof d) if (d.ino) return 0;
    return 1;
}
static void release(struct fs *f, int i) {
    if (--f->ino[i].nlink) return;
    shrink(f, &f->ino[i], 0);
    memset(&f->ino[i], 0, sizeof f->ino[i]);
}
int fs_link(struct fs *f, int ino, int dir, const char *name) {
    struct dirent_ d;
    if (!valid(ino) || f->ino[ino].type != FT_FILE || !isdir(f, dir) || !goodname(name)) return -1;
    if (f->ino[ino].nlink == UINT16_MAX || dfind(f, dir, name, &d) >= 0 || addent(f, dir, name, ino)) return -1;
    f->ino[ino].nlink++;
    return 0;
}
int fs_unlink(struct fs *f, int dir, const char *name) {
    struct dirent_ d;
    if (!isdir(f, dir)) return -1;
    long off = dfind(f, dir, name, &d);
    if (off < 0 || (isdir(f, d.ino) && !isempty(f, d.ino))) return -1;
    setent(f, dir, off, 0);
    release(f, d.ino);
    return 0;
}
static int below(const struct fs *f, int top, int want) {
    struct dirent_ d;
    if (top == want) return 1;
    for (size_t o = 0; isdir(f, top) && readent(f, top, o, &d); o += sizeof d)
        if (d.ino && below(f, d.ino, want)) return 1;
    return 0;
}
int fs_rename(struct fs *f, int sdir, const char *sname, int ddir, const char *dname) {
    struct dirent_ s, t;
    if (!isdir(f, sdir) || !isdir(f, ddir) || !goodname(dname)) return -1;
    long so = dfind(f, sdir, sname, &s);
    if (so < 0 || (isdir(f, s.ino) && below(f, s.ino, ddir))) return -1;   /* no cycles */
    long to = dfind(f, ddir, dname, &t);
    if (to >= 0) {
        if (t.ino == s.ino) return 0;
        if (f->ino[t.ino].type != f->ino[s.ino].type || (isdir(f, t.ino) && !isempty(f, t.ino))) return -1;
        setent(f, ddir, to, s.ino);
        release(f, t.ino);
    } else if (addent(f, ddir, dname, s.ino)) {
        return -1;
    }
    setent(f, sdir, so, 0);
    return 0;
}
size_t fs_freeblocks(const struct fs *f) {
    size_t n = 0;
    for (int i = 0; i < FS_NBLK; i++) n += !f->bmap[i];
    return n;
}

/* fsck: clear a pointer that is out of range or already claimed; returns the block if kept. */
static uint16_t claim(uint8_t *used, uint16_t b, int *fixes) {
    if (!b) return 0;
    if (b >= FS_NBLK || used[b]) { ++*fixes; return 0; }
    used[b] = 1;
    return b;
}
static void checktable(struct fs *f, int tbl, int depth, uint8_t *used, int *fixes) {
    for (size_t i = 0; i < FS_NIND; i++) {
        uint16_t b = get16(f, tbl, i), k = claim(used, b, fixes);
        if (k != b) set16(f, tbl, i, k);
        if (k && depth) checktable(f, k, 0, used, fixes);
    }
}
static void walk(struct fs *f, int dir, uint16_t *refs, int *fixes) {
    struct dirent_ d;
    for (size_t o = 0; readent(f, dir, o, &d); o += sizeof d) {
        if (!d.ino) continue;
        int bad = !valid(d.ino) || !f->ino[d.ino].type || d.name[FS_NAMEMAX] || !goodname(d.name)
                  || (f->ino[d.ino].type == FT_DIR && (refs[d.ino] || d.ino == FS_ROOT));
        if (bad) { setent(f, dir, (long)o, 0); ++*fixes; continue; }
        refs[d.ino]++;
        if (f->ino[d.ino].type == FT_DIR) walk(f, d.ino, refs, fixes);
    }
}
int fs_fsck(struct fs *f) {
    uint8_t used[FS_NBLK] = {1};
    uint16_t refs[FS_NINO] = {0};
    int fixes = 0;
    if (f->ino[FS_ROOT].type != FT_DIR) { f->ino[FS_ROOT] = (struct inode){.type = FT_DIR, .nlink = 1}; fixes++; }
    memset(&f->ino[0], 0, sizeof f->ino[0]);
    for (int i = 1; i < FS_NINO; i++) {                 /* phase 1: block pointers and sizes */
        struct inode *ip = &f->ino[i];
        if (ip->type > FT_DIR) { memset(ip, 0, sizeof *ip); fixes++; }
        if (!ip->type) continue;
        for (int k = 0; k < FS_NDIR; k++) ip->db[k] = claim(used, ip->db[k], &fixes);
        ip->ib = claim(used, ip->ib, &fixes);
        if (ip->ib) checktable(f, ip->ib, 0, used, &fixes);
        ip->dib = claim(used, ip->dib, &fixes);
        if (ip->dib) checktable(f, ip->dib, 1, used, &fixes);
        size_t max = ip->type == FT_DIR ? (size_t)FS_NINO * 4 * sizeof(struct dirent_) : MAXSIZE;
        if (ip->size > max) { ip->size = (uint32_t)max; fixes++; }
    }
    walk(f, FS_ROOT, refs, &fixes);                     /* phase 2: names */
    refs[FS_ROOT] = 1;
    for (int i = 1; i < FS_NINO; i++) {                 /* phase 3: link counts, orphans */
        if (!f->ino[i].type) continue;
        if (!refs[i]) { memset(&f->ino[i], 0, sizeof f->ino[i]); fixes++; }
        else if (f->ino[i].nlink != refs[i]) { f->ino[i].nlink = refs[i]; fixes++; }
    }
    memset(used, 0, sizeof used);                       /* phase 4: rebuild the bitmap */
    used[0] = 1;
    for (int i = 1, dummy = 0; i < FS_NINO; i++) {
        struct inode *ip = &f->ino[i];
        if (!ip->type) continue;
        for (int k = 0; k < FS_NDIR; k++) claim(used, ip->db[k], &dummy);
        if (claim(used, ip->ib, &dummy)) checktable(f, ip->ib, 0, used, &dummy);
        if (claim(used, ip->dib, &dummy)) checktable(f, ip->dib, 1, used, &dummy);
    }
    if (memcmp(used, f->bmap, sizeof used)) { memcpy(f->bmap, used, sizeof used); fixes++; }
    return fixes;
}
/* Images are raw and only portable between builds with the same layout and byte order. */
int fs_save(const struct fs *f, const char *path) {
    FILE *o = fopen(path, "wb");
    if (!o) return -1;
    int ok = fwrite(f, sizeof *f, 1, o) == 1;
    return fclose(o) == 0 && ok ? 0 : -1;
}
int fs_load(struct fs *f, const char *path) {
    FILE *in = fopen(path, "rb");
    if (!in) return -1;
    int ok = fread(f, sizeof *f, 1, in) == 1 && fgetc(in) == EOF;
    fclose(in);
    if (!ok) return -1;
    fs_fsck(f);
    return 0;
}
