/*
 * Key/value library over two files.
 *
 * name.idx: magic with the number of chains, free list head, the chain heads,
 *           then index records. All numbers are fixed-width ASCII.
 *             head:   "DB2:nnnnn " (PTR_SZ characters), then
 *                     nhash+1 fields of PTR_SZ characters, then '\n'
 *             record: next(PTR_SZ) keylen(4) datoff(12) datlen(6) keycap(4)
 *                     datcap(6), key padded to keycap, '\n'
 * name.dat: data records, each followed by '\n', padded to datcap.
 *
 * Locking: one record lock per hash chain head (readers share it, writers own
 * it), one on the free list head, one on byte 0 of .dat while appending.
 * Deleted records are unlinked from their chain and pushed on the free list;
 * a later insert reuses the first one large enough.
 */
#include "apue.h"
#include "apue_db.h"

#define PTR_SZ   10
#define NHASH    137
#define HDR_SZ   (PTR_SZ + 4 + 12 + 6 + 4 + 6)
#define MAXHASH  9973
#define FREE_OFF ((off_t)PTR_SZ)
#define HASH_OFF ((off_t)(2 * PTR_SZ))
#define TABLE_SZ(n) (((off_t)(n) + 2) * PTR_SZ + 1)

struct db_handle {
    int idxfd, datfd;
    int nhash, sync;
    off_t next_scan;            /* cursor of db_nextrec */
    char data[DB_DATAMAX + 1];
};

struct rec {
    off_t off, next, datoff;
    int keylen, datlen, keycap, datcap;
    char key[DB_KEYMAX + 1];
};

static void must(int ok, const char *what)
{
    if (!ok)
        err_dump("database: %s", what);
}
static void lock(int fd, int type, off_t off, off_t len)
{
    must(lock_reg(fd, F_SETLKW, type, off, SEEK_SET, len) == 0, "lock error");
}
static void unlock(int fd, off_t off, off_t len)
{
    must(un_lock(fd, off, SEEK_SET, len) == 0, "unlock error");
}

static off_t field(const char *s, int width)
{
    char tmp[16];
    memcpy(tmp, s, width);
    tmp[width] = 0;
    return (off_t)atoll(tmp);
}

static off_t read_ptr(struct db_handle *db, off_t at)
{
    char buf[PTR_SZ];
    must(pread(db->idxfd, buf, PTR_SZ, at) == PTR_SZ, "cannot read pointer");
    return field(buf, PTR_SZ);
}

static void write_ptr(struct db_handle *db, off_t at, off_t val)
{
    char buf[PTR_SZ + 1];
    snprintf(buf, sizeof buf, "%*lld", PTR_SZ, (long long)val);
    must(pwrite(db->idxfd, buf, PTR_SZ, at) == PTR_SZ, "cannot write pointer");
}

/* returns 0 at end of file */
static int read_rec(struct db_handle *db, off_t off, struct rec *r)
{
    char h[HDR_SZ];
    ssize_t n = pread(db->idxfd, h, HDR_SZ, off);
    if (n == 0)
        return 0;
    must(n == HDR_SZ, "short index record");
    r->off = off;
    r->next = field(h, PTR_SZ);
    r->keylen = (int)field(h + PTR_SZ, 4);
    r->datoff = field(h + PTR_SZ + 4, 12);
    r->datlen = (int)field(h + PTR_SZ + 16, 6);
    r->keycap = (int)field(h + PTR_SZ + 22, 4);
    r->datcap = (int)field(h + PTR_SZ + 26, 6);
    must(r->keylen >= 0 && r->keylen <= DB_KEYMAX && r->keycap >= r->keylen &&
         r->keycap <= DB_KEYMAX, "corrupt index record");
    must(pread(db->idxfd, r->key, r->keylen, off + HDR_SZ) == r->keylen, "short key");
    r->key[r->keylen] = 0;
    return 1;
}

static void write_rec(struct db_handle *db, const struct rec *r)
{
    char buf[HDR_SZ + DB_KEYMAX + 2];
    snprintf(buf, sizeof buf, "%*lld%4d%12lld%6d%4d%6d%-*s\n", PTR_SZ, (long long)r->next,
             r->keylen, (long long)r->datoff, r->datlen, r->keycap, r->datcap,
             r->keycap, r->key);
    ssize_t len = HDR_SZ + r->keycap + 1;
    must(pwrite(db->idxfd, buf, len, r->off) == len, "cannot write index record");
}

static void write_data(struct db_handle *db, const struct rec *r, const char *data)
{
    char nl = '\n';
    must(pwrite(db->datfd, data, r->datlen, r->datoff) == r->datlen &&
         pwrite(db->datfd, &nl, 1, r->datoff + r->datlen) == 1, "cannot write data");
}

unsigned db_hash(const char *key, unsigned nhash)
{
    unsigned long h = 0;
    for (int i = 1; *key; key++, i++)
        h += (unsigned char)*key * (unsigned long)i;
    return (unsigned)(h % nhash);
}

static off_t chain_of(const struct db_handle *db, const char *key)
{
    return HASH_OFF + (off_t)db_hash(key, (unsigned)db->nhash) * PTR_SZ;
}

/* data first: the index must never point at data that could be lost */
static void flush(struct db_handle *db)
{
    if (db->sync)
        must(fdatasync(db->datfd) == 0 && fdatasync(db->idxfd) == 0, "fsync");
}

/* chain lock held. prev receives the offset of the pointer leading to r. */
static int find(struct db_handle *db, off_t chain, const char *key, struct rec *r, off_t *prev)
{
    *prev = chain;
    for (off_t off = read_ptr(db, chain); off != 0; off = r->next) {
        must(read_rec(db, off, r), "dangling chain pointer");
        if (strcmp(r->key, key) == 0)
            return 1;
        *prev = off;
    }
    return 0;
}

static DBHANDLE open_db(const char *pathname, int oflag, int mode, int nhash)
{
    struct db_handle *db = calloc(1, sizeof *db);
    size_t len = strlen(pathname);
    char *name = malloc(len + 5);
    if (db == NULL || name == NULL)
        err_dump("db_open: malloc error");
    /* truncation is done later, under the lock */
    int flags = oflag & ~O_TRUNC;
    sprintf(name, "%s.idx", pathname);
    db->idxfd = open(name, flags, mode);
    sprintf(name, "%s.dat", pathname);
    db->datfd = open(name, flags, mode);
    free(name);
    if (db->idxfd < 0 || db->datfd < 0) {
        db_close(db);
        return NULL;
    }
    struct stat st;
    if (oflag & (O_CREAT | O_TRUNC)) {
        lock(db->idxfd, F_WRLCK, 0, 0);
        if (oflag & O_TRUNC)
            must(ftruncate(db->idxfd, 0) == 0 && ftruncate(db->datfd, 0) == 0, "truncate");
        must(fstat(db->idxfd, &st) == 0, "fstat");
        if (st.st_size == 0) {
            size_t size = (size_t)TABLE_SZ(nhash);
            char *table = malloc(size + 1);
            must(table != NULL, "malloc");
            sprintf(table, "DB2:%05d ", nhash);
            for (int i = 0; i <= nhash; i++)
                sprintf(table + (i + 1) * PTR_SZ, "%*d", PTR_SZ, 0);
            table[size - 1] = '\n';
            must(pwrite(db->idxfd, table, size, 0) == (ssize_t)size, "cannot initialise index");
            free(table);
        }
        unlock(db->idxfd, 0, 0);
    }
    char magic[PTR_SZ + 1] = "";
    if (pread(db->idxfd, magic, PTR_SZ, 0) != PTR_SZ || sscanf(magic, "DB2:%d", &db->nhash) != 1 ||
        db->nhash < 1 || db->nhash > MAXHASH) {
        db_close(db);
        errno = EINVAL;             /* not ours, or the older format */
        return NULL;
    }
    db_rewind(db);
    return db;
}

DBHANDLE db_open(const char *pathname, int oflag, ...)
{
    int mode = 0;
    if (oflag & O_CREAT) {
        va_list ap;
        va_start(ap, oflag);
        mode = va_arg(ap, int);
        va_end(ap);
    }
    return open_db(pathname, oflag, mode, NHASH);
}

DBHANDLE db_create(const char *pathname, int nhash, int mode)
{
    if (nhash < 1 || nhash > MAXHASH) {
        errno = EINVAL;
        return NULL;
    }
    return open_db(pathname, O_RDWR | O_CREAT | O_TRUNC, mode, nhash);
}

void db_setsync(DBHANDLE db, int on) { db->sync = on; }
int db_nhash(DBHANDLE db) { return db->nhash; }

void db_close(DBHANDLE db)
{
    if (db->idxfd >= 0)
        close(db->idxfd);
    if (db->datfd >= 0)
        close(db->datfd);
    free(db);
}

static char *load(struct db_handle *db, const struct rec *r)
{
    must(r->datlen <= DB_DATAMAX &&
         pread(db->datfd, db->data, r->datlen, r->datoff) == r->datlen, "cannot read data");
    db->data[r->datlen] = 0;
    return db->data;
}

char *db_fetch(DBHANDLE db, const char *key)
{
    struct rec r;
    off_t prev, chain = chain_of(db, key);
    char *result = NULL;
    lock(db->idxfd, F_RDLCK, chain, 1);
    if (find(db, chain, key, &r, &prev))
        result = load(db, &r);
    unlock(db->idxfd, chain, 1);
    return result;
}

/* chain lock held */
static void release(struct db_handle *db, struct rec *r, off_t prev)
{
    lock(db->idxfd, F_WRLCK, FREE_OFF, 1);
    write_ptr(db, prev, r->next);
    r->next = read_ptr(db, FREE_OFF);
    memset(r->key, ' ', r->keylen);
    write_rec(db, r);
    write_ptr(db, FREE_OFF, r->off);
    unlock(db->idxfd, FREE_OFF, 1);
}

/* chain lock held */
static void insert(struct db_handle *db, off_t chain, const char *key, const char *data,
                   int keylen, int datlen)
{
    struct rec r;
    off_t prev = FREE_OFF;
    int reused = 0;

    lock(db->idxfd, F_WRLCK, FREE_OFF, 1);
    for (off_t off = read_ptr(db, FREE_OFF); off != 0; off = r.next) {
        must(read_rec(db, off, &r), "dangling free pointer");
        if (r.keycap >= keylen && r.datcap >= datlen) {
            write_ptr(db, prev, r.next);
            reused = 1;
            break;
        }
        prev = off;
    }
    r.keylen = keylen;
    r.datlen = datlen;
    memcpy(r.key, key, keylen + 1);
    if (!reused) {
        /* appends are serialised by the free list lock */
        r.off = lseek(db->idxfd, 0, SEEK_END);
        r.datoff = lseek(db->datfd, 0, SEEK_END);
        must(r.off >= 0 && r.datoff >= 0, "lseek");
        r.keycap = keylen;
        r.datcap = datlen;
    }
    write_data(db, &r, data);
    r.next = read_ptr(db, chain);
    write_rec(db, &r);
    write_ptr(db, chain, r.off);
    unlock(db->idxfd, FREE_OFF, 1);
}

int db_store(DBHANDLE db, const char *key, const char *data, int flag)
{
    size_t keylen = strlen(key), datlen = strlen(data);
    if ((flag != DB_INSERT && flag != DB_REPLACE && flag != DB_STORE) ||
        keylen == 0 || keylen > DB_KEYMAX || datlen > DB_DATAMAX || key[0] == ' ') {
        errno = EINVAL;
        return -1;
    }
    struct rec r;
    off_t prev, chain = chain_of(db, key);
    int rc = 0;
    lock(db->idxfd, F_WRLCK, chain, 1);
    if (find(db, chain, key, &r, &prev)) {
        if (flag == DB_INSERT) {
            rc = 1;
        } else if ((int)datlen <= r.datcap) {
            r.datlen = (int)datlen;
            write_data(db, &r, data);
            write_rec(db, &r);
        } else {
            release(db, &r, prev);
            insert(db, chain, key, data, (int)keylen, (int)datlen);
        }
    } else if (flag == DB_REPLACE) {
        errno = ENOENT;
        rc = -1;
    } else {
        insert(db, chain, key, data, (int)keylen, (int)datlen);
    }
    if (rc == 0)
        flush(db);
    unlock(db->idxfd, chain, 1);
    return rc;
}

int db_delete(DBHANDLE db, const char *key)
{
    struct rec r;
    off_t prev, chain = chain_of(db, key);
    int rc = -1;
    lock(db->idxfd, F_WRLCK, chain, 1);
    if (find(db, chain, key, &r, &prev)) {
        release(db, &r, prev);
        flush(db);
        rc = 0;
    }
    unlock(db->idxfd, chain, 1);
    return rc;
}

void db_rewind(DBHANDLE db) { db->next_scan = TABLE_SZ(db->nhash); }

/*
 * Sequential scan. Freed records have a blank key and are skipped. The free
 * list lock keeps writers from moving records on or off it while we read.
 */
char *db_nextrec(DBHANDLE db, char *key)
{
    struct rec r;
    char *result = NULL;
    lock(db->idxfd, F_RDLCK, FREE_OFF, 1);
    while (read_rec(db, db->next_scan, &r)) {
        db->next_scan += HDR_SZ + r.keycap + 1;
        if (strspn(r.key, " ") == (size_t)r.keylen)
            continue;
        if (key != NULL)
            strcpy(key, r.key);
        result = load(db, &r);
        break;
    }
    unlock(db->idxfd, FREE_OFF, 1);
    return result;
}
