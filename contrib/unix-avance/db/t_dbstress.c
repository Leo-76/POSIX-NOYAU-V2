/*
 * Several processes hammer one database, each on its own keys, and check every
 * answer against what they know they stored.  usage: t_dbstress path [nproc [nrec]]
 */
#include "apue.h"
#include "apue_db.h"

static void child(const char *path, int id, int nrec)
{
    DBHANDLE db = db_open(path, O_RDWR);
    if (db == NULL)
        err_sys("db_open error");
    int *ver = calloc(nrec, sizeof *ver);   /* 0 means absent */
    char key[64], val[256];
    srand(id + 1);
    for (int op = 0; op < nrec * 12; op++) {
        int k = rand() % nrec, what = rand() % 4;
        snprintf(key, sizeof key, "k%d_%d", id, k);
        if (what == 0) {
            if ((db_delete(db, key) == 0) != (ver[k] != 0))
                err_quit("delete mismatch on %s", key);
            ver[k] = 0;
        } else if (what == 1) {
            int v = rand() % 200 + 1;
            snprintf(val, sizeof val, "%0*d", v, v);
            if (db_store(db, key, val, DB_STORE) != 0)
                err_sys("store failed on %s", key);
            ver[k] = v;
        } else {
            char *got = db_fetch(db, key);
            if (ver[k] == 0 ? got != NULL
                            : got == NULL || atoi(got) != ver[k] || (int)strlen(got) != ver[k])
                err_quit("fetch mismatch on %s", key);
        }
    }
    int expect = 0, found = 0;
    for (int k = 0; k < nrec; k++)
        expect += ver[k] != 0;
    char prefix[32], name[DB_KEYMAX + 1];
    snprintf(prefix, sizeof prefix, "k%d_", id);
    db_rewind(db);
    while (db_nextrec(db, name) != NULL)
        found += strncmp(name, prefix, strlen(prefix)) == 0;
    /* other writers may move records during a scan, so only check alone */
    if (getenv("DBSTRESS_ALONE") != NULL && found != expect)
        err_quit("scan found %d of %d", found, expect);
    db_close(db);
    exit(0);
}

int main(int argc, char *argv[])
{
    if (argc < 2)
        err_quit("usage: t_dbstress path [nproc [nrec]]");
    int nproc = argc > 2 ? atoi(argv[2]) : 4, nrec = argc > 3 ? atoi(argv[3]) : 200;
    DBHANDLE db = db_open(argv[1], O_RDWR | O_CREAT | O_TRUNC, FILE_MODE);
    if (db == NULL)
        err_sys("db_open error");
    db_close(db);
    if (nproc == 1)
        setenv("DBSTRESS_ALONE", "1", 1);
    for (int i = 0; i < nproc; i++) {
        pid_t pid = fork();
        if (pid < 0)
            err_sys("fork error");
        if (pid == 0)
            child(argv[1], i, nrec);
    }
    int status, bad = 0;
    while (wait(&status) > 0)
        bad |= !WIFEXITED(status) || WEXITSTATUS(status) != 0;
    printf("%s\n", bad ? "FAILED" : "ok");
    return bad;
}
