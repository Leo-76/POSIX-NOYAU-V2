/* <ndbm.h>; every function is prefixed with px_. */
#ifndef PX_NDBM_H
#define PX_NDBM_H

#include <stddef.h>
#include <sys/types.h>

typedef struct {
    void *dptr;
    size_t dsize;
} px_datum;
typedef struct px_dbm px_DBM;

enum { PX_DBM_INSERT, PX_DBM_REPLACE };

px_DBM *px_dbm_open(const char *name, int flags, mode_t mode);
void px_dbm_close(px_DBM *db);
px_datum px_dbm_fetch(px_DBM *db, px_datum key);
int px_dbm_store(px_DBM *db, px_datum key, px_datum content, int mode);
int px_dbm_delete(px_DBM *db, px_datum key);
px_datum px_dbm_nextkey(px_DBM *db);
px_datum px_dbm_firstkey(px_DBM *db);
int px_dbm_error(px_DBM *db);
int px_dbm_clearerr(px_DBM *db);

#endif
