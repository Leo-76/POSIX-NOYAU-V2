/* <ndbm.h>. The database is one append-only file, NAME.pag, of records
 * {key length, value length or -1 for a deletion, key, value}; the index is
 * kept in memory. One writer at a time. */
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "px_ndbm.h"

struct record {
    char *data;                     /* key then value */
    size_t klen, vlen;
    int live;
};

struct px_dbm {
    int fd, writable, error;
    struct record *list;
    size_t count, size, next;
};

static struct record *find(px_DBM *db, px_datum key)
{
    for (size_t i = 0; i < db->count; i++)
        if (db->list[i].live && db->list[i].klen == key.dsize
            && memcmp(db->list[i].data, key.dptr, key.dsize) == 0)
            return &db->list[i];
    return NULL;
}

/* Takes ownership of data. */
static int remember(px_DBM *db, char *data, size_t klen, size_t vlen)
{
    px_datum key = {data, klen};
    struct record *r = find(db, key);

    if (r != NULL) {
        free(r->data);
    } else {
        if (db->count == db->size) {
            size_t size = db->size != 0 ? db->size * 2 : 32;
            struct record *grown = realloc(db->list, size * sizeof *grown);

            if (grown == NULL) {
                free(data);
                return -1;
            }
            db->list = grown;
            db->size = size;
        }
        r = &db->list[db->count++];
    }
    *r = (struct record){data, klen, vlen, 1};
    return 0;
}

static int load(px_DBM *db)
{
    uint32_t head[2];

    for (;;) {
        ssize_t n = read(db->fd, head, sizeof head);
        size_t vlen, total;
        char *data;

        if (n != sizeof head)
            return n < 0 ? -1 : 0;
        vlen = head[1] == UINT32_MAX ? 0 : head[1];
        total = (size_t)head[0] + vlen;
        if (head[0] > INT_MAX / 2 || vlen > INT_MAX / 2)
            break;
        data = malloc(total + 1);
        if (data == NULL)
            return -1;
        if (read(db->fd, data, total) != (ssize_t)total) {
            free(data);
            return 0;               /* an interrupted write at the end */
        }
        if (head[1] == UINT32_MAX) {
            struct record *r = find(db, (px_datum){data, head[0]});

            if (r != NULL)
                r->live = 0;
            free(data);
        } else if (remember(db, data, head[0], vlen) != 0) {
            return -1;
        }
    }
    errno = EINVAL;
    return -1;
}

px_DBM *px_dbm_open(const char *name, int flags, mode_t mode)
{
    char path[PATH_MAX];
    px_DBM *db;

    if (snprintf(path, sizeof path, "%s.pag", name) >= (int)sizeof path) {
        errno = ENAMETOOLONG;
        return NULL;
    }
    db = calloc(1, sizeof *db);
    if (db == NULL)
        return NULL;
    db->writable = (flags & O_ACCMODE) != O_RDONLY;
    if ((flags & O_ACCMODE) == O_WRONLY)
        flags = (flags & ~O_ACCMODE) | O_RDWR;
    db->fd = open(path, flags | O_CLOEXEC, mode);
    if (db->fd < 0 || load(db) != 0) {
        px_dbm_close(db);
        return NULL;
    }
    return db;
}

void px_dbm_close(px_DBM *db)
{
    if (db->fd >= 0)
        close(db->fd);
    for (size_t i = 0; i < db->count; i++)
        free(db->list[i].data);
    free(db->list);
    free(db);
}

px_datum px_dbm_fetch(px_DBM *db, px_datum key)
{
    struct record *r = find(db, key);

    if (r == NULL)
        return (px_datum){NULL, 0};
    return (px_datum){r->data + r->klen, r->vlen};
}

static int append(px_DBM *db, const char *data, uint32_t klen, uint32_t vlen)
{
    size_t body = (size_t)klen + (vlen == UINT32_MAX ? 0 : vlen), total = 8 + body;
    uint32_t head[2] = {klen, vlen};
    char *block = malloc(total);
    int ok;

    if (block == NULL)
        return -1;
    memcpy(block, head, 8);
    memcpy(block + 8, data, body);
    ok = lseek(db->fd, 0, SEEK_END) >= 0 && write(db->fd, block, total) == (ssize_t)total;
    free(block);
    if (!ok)
        db->error = 1;
    return ok ? 0 : -1;
}

/* Returns 1 if the key exists and mode is DBM_INSERT. */
int px_dbm_store(px_DBM *db, px_datum key, px_datum content, int mode)
{
    char *data;

    if (!db->writable || key.dsize > INT_MAX / 2 || content.dsize > INT_MAX / 2) {
        errno = db->writable ? EINVAL : EPERM;
        db->error = 1;
        return -1;
    }
    if (mode == PX_DBM_INSERT && find(db, key) != NULL)
        return 1;
    data = malloc(key.dsize + content.dsize + 1);
    if (data == NULL)
        return -1;
    memcpy(data, key.dptr, key.dsize);
    memcpy(data + key.dsize, content.dptr, content.dsize);
    if (append(db, data, (uint32_t)key.dsize, (uint32_t)content.dsize) != 0) {
        free(data);
        return -1;
    }
    return remember(db, data, key.dsize, content.dsize);
}

int px_dbm_delete(px_DBM *db, px_datum key)
{
    struct record *r = find(db, key);

    if (r == NULL || !db->writable) {
        errno = r == NULL ? ENOENT : EPERM;
        return -1;
    }
    if (append(db, r->data, (uint32_t)r->klen, UINT32_MAX) != 0)
        return -1;
    r->live = 0;
    return 0;
}

px_datum px_dbm_nextkey(px_DBM *db)
{
    while (db->next < db->count) {
        struct record *r = &db->list[db->next++];

        if (r->live)
            return (px_datum){r->data, r->klen};
    }
    return (px_datum){NULL, 0};
}

px_datum px_dbm_firstkey(px_DBM *db)
{
    db->next = 0;
    return px_dbm_nextkey(db);
}

int px_dbm_error(px_DBM *db)
{
    return db->error;
}

int px_dbm_clearerr(px_DBM *db)
{
    db->error = 0;
    return 0;
}
