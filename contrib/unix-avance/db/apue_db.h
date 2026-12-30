#ifndef APUE_DB_H
#define APUE_DB_H
#include <stddef.h>

typedef struct db_handle *DBHANDLE;

DBHANDLE db_open(const char *pathname, int oflag, ...);
void db_close(DBHANDLE db);
/* create (or truncate) a database with nhash chains, 1 to 9973 */
DBHANDLE db_create(const char *pathname, int nhash, int mode);
/* when on, a change is on stable storage before db_store or db_delete returns */
void db_setsync(DBHANDLE db, int on);
int db_nhash(DBHANDLE db);
unsigned db_hash(const char *key, unsigned nhash);
char *db_fetch(DBHANDLE db, const char *key);
int db_store(DBHANDLE db, const char *key, const char *data, int flag);
int db_delete(DBHANDLE db, const char *key);
void db_rewind(DBHANDLE db);
char *db_nextrec(DBHANDLE db, char *key);

/* db_store flags */
#define DB_INSERT  1    /* new record only: 1 if the key exists */
#define DB_REPLACE 2    /* existing record only: -1/ENOENT otherwise */
#define DB_STORE   3    /* either */

#define DB_KEYMAX  512
#define DB_DATAMAX 4096
#endif
