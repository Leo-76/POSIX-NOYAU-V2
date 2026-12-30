/* <ndbm.h>: a small database. The whole table is held in memory and the file <name>.pag is
 * rewritten atomically by dbm_close (and every 1000 changes); <name>.dir only marks the database.
 * One writer at a time is assumed. */
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "../include/ndbm.h"
typedef struct Rec { struct Rec *next; size_t ks, vs; unsigned char data[]; } Rec;
#define BUCKETS 4096
struct p17_dbm { char *path; Rec *table[BUCKETS]; int writable, dirty, error; mode_t mode; unsigned bucket; Rec *cursor; };
static unsigned hash(const void *p, size_t n) { const unsigned char *s = p; uint32_t h = 2166136261u; while (n--) h = (h ^ *s++) * 16777619u; return h % BUCKETS; }
static Rec **find(DBM *d, datum key) {
    Rec **p = &d->table[hash(key.dptr, key.dsize)];
    while (*p && !((*p)->ks == key.dsize && !memcmp((*p)->data, key.dptr, key.dsize))) p = &(*p)->next;
    return p;
}
static int insert(DBM *d, datum key, datum value) {
    Rec *r = malloc(sizeof *r + key.dsize + value.dsize);
    if (!r) return -1;
    Rec **p = find(d, key);
    r->ks = key.dsize; r->vs = value.dsize;
    memcpy(r->data, key.dptr, key.dsize);
    if (value.dsize) memcpy(r->data + key.dsize, value.dptr, value.dsize);
    r->next = *p ? (*p)->next : NULL;
    if (*p) { if (d->cursor == *p) d->cursor = r; free(*p); }
    *p = r;
    return 0;
}
static int save(DBM *d) {
    char tmp[PATH_MAX];
    snprintf(tmp, sizeof tmp, "%s.pag.XXXXXX", d->path);
    int fd = mkstemp(tmp);
    if (fd < 0) return -1;
    fchmod(fd, d->mode);
    FILE *f = fdopen(fd, "w");
    if (!f) { close(fd); unlink(tmp); return -1; }
    fwrite("P17DBM1", 1, 8, f);
    for (int i = 0; i < BUCKETS; i++)
        for (Rec *r = d->table[i]; r; r = r->next) {
            uint64_t len[2] = {r->ks, r->vs};
            fwrite(len, 8, 2, f); fwrite(r->data, 1, r->ks + r->vs, f);
        }
    int bad = ferror(f);
    bad |= fclose(f);
    char name[PATH_MAX];
    snprintf(name, sizeof name, "%s.pag", d->path);
    if (bad || rename(tmp, name)) { unlink(tmp); return -1; }
    d->dirty = 0;
    return 0;
}
static void release(DBM *d) {
    for (int i = 0; i < BUCKETS; i++) for (Rec *r = d->table[i], *n; r; r = n) { n = r->next; free(r); }
    free(d->path); free(d);
}
DBM *dbm_open(const char *file, int flags, mode_t mode) {
    DBM *d = calloc(1, sizeof *d);
    if (!d || !(d->path = strdup(file))) { free(d); return NULL; }
    d->writable = (flags & O_ACCMODE) != O_RDONLY;
    char name[PATH_MAX];
    snprintf(name, sizeof name, "%s.dir", file);
    int fd = open(name, (d->writable ? flags & (O_CREAT | O_EXCL) : 0) | (d->writable ? O_RDWR : O_RDONLY), mode);
    if (fd < 0) { release(d); return NULL; }
    close(fd);
    snprintf(name, sizeof name, "%s.pag", file);
    struct stat st;
    d->mode = stat(name, &st) ? mode & 0777 : st.st_mode & 0777;
    FILE *f = flags & O_TRUNC && d->writable ? NULL : fopen(name, "r");
    if (f) {
        char magic[8];
        size_t got = fread(magic, 1, 8, f);
        if (got && (got != 8 || memcmp(magic, "P17DBM1", 8))) goto bad;
        uint64_t len[2];
        while (fread(len, 8, 2, f) == 2) {
            if (len[0] > 1u << 28 || len[1] > 1u << 28) goto bad;
            unsigned char *buf = malloc((size_t)(len[0] + len[1]) + 1);
            if (!buf || fread(buf, 1, (size_t)(len[0] + len[1]), f) != len[0] + len[1]) { free(buf); goto bad; }
            insert(d, (datum){buf, (size_t)len[0]}, (datum){buf + len[0], (size_t)len[1]});
            free(buf);
        }
        fclose(f);
    } else {
        d->dirty = d->writable;
        if (d->writable && save(d)) { release(d); return NULL; }
    }
    return d;
bad:
    fclose(f);
    release(d);
    errno = EINVAL;
    return NULL;
}
void dbm_close(DBM *d) { if (d->dirty) save(d); release(d); }
datum dbm_fetch(DBM *d, datum key) {
    Rec *r = *find(d, key);
    return r ? (datum){r->data + r->ks, r->vs} : (datum){NULL, 0};
}
static int changed(DBM *d) {
    if (++d->dirty >= 1000 && save(d)) { d->error = 1; return -1; }
    return 0;
}
int dbm_store(DBM *d, datum key, datum value, int mode) {
    if (!d->writable) { errno = EPERM; d->error = 1; return -1; }
    if (mode == DBM_INSERT && *find(d, key)) return 1;
    if (insert(d, key, value)) { d->error = 1; return -1; }
    return changed(d);
}
int dbm_delete(DBM *d, datum key) {
    if (!d->writable) { errno = EPERM; d->error = 1; return -1; }
    Rec **p = find(d, key), *r = *p;
    if (!r) return -1;
    if (d->cursor == r) d->cursor = r->next;
    *p = r->next;
    free(r);
    return changed(d);
}
static datum key_at(DBM *d) {
    while (!d->cursor && d->bucket + 1 < BUCKETS) d->cursor = d->table[++d->bucket];
    if (!d->cursor) return (datum){NULL, 0};
    Rec *r = d->cursor;
    d->cursor = r->next;
    return (datum){r->data, r->ks};
}
datum dbm_firstkey(DBM *d) { d->bucket = 0; d->cursor = d->table[0]; return key_at(d); }
datum dbm_nextkey(DBM *d) { return key_at(d); }
int dbm_error(DBM *d) { return d->error; }
int dbm_clearerr(DBM *d) { d->error = 0; return 0; }
