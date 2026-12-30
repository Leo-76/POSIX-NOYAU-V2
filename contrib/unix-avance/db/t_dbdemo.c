/* Create a database holding three records (Figure 20.3). */
#include "apue.h"
#include "apue_db.h"

int main(int argc, char *argv[])
{
    const char *path = argc > 1 ? argv[1] : "db4";
    DBHANDLE db = db_open(path, O_RDWR | O_CREAT | O_TRUNC, FILE_MODE);
    if (db == NULL)
        err_sys("db_open error");
    const char *kv[][2] = { {"Alpha", "data1"}, {"beta", "Data for beta"}, {"gamma", "record3"} };
    for (int i = 0; i < 3; i++)
        if (db_store(db, kv[i][0], kv[i][1], DB_INSERT) != 0)
            err_quit("db_store error for %s", kv[i][0]);
    char key[DB_KEYMAX + 1], *data;
    db_rewind(db);
    while ((data = db_nextrec(db, key)) != NULL)
        printf("%s=%s\n", key, data);
    db_close(db);
    return 0;
}
