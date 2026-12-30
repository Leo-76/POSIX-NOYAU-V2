/* Ex. 20.6: histogram of the hash chain lengths of a database */
#include "apue.h"
#include "apue_db.h"
int main(int argc, char *argv[])
{
    if (argc != 2) err_quit("usage: ex20_6 database");
    DBHANDLE db = db_open(argv[1], O_RDONLY);
    if (db == NULL) err_sys("db_open");
    int n = db_nhash(db);
    long *len = calloc(n, sizeof *len), total = 0, max = 0;
    if (len == NULL) err_sys("calloc");
    char key[DB_KEYMAX + 1];
    while (db_nextrec(db, key) != NULL) {
        len[db_hash(key, n)]++;
        total++;
    }
    for (int i = 0; i < n; i++)
        if (len[i] > max) max = len[i];
    printf("%ld records, %d chains, mean %.2f, longest %ld\n", total, n, (double)total / n, max);
    for (long l = 0; l <= max; l++) {
        int c = 0;
        for (int i = 0; i < n; i++) c += len[i] == l;
        if (c) printf("length %3ld: %d chains\n", l, c);
    }
    db_close(db);
    return 0;
}
