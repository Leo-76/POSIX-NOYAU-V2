/* Ex. 20.10: convert a database to a new one with another number of chains */
#include "apue.h"
/*
 * ex20_10 [-1] from to nhash
 * -1: "from" is in the first format of this project (137 chains, no magic).
 */
#include "apue_db.h"
static long num(const char *p, int w)
{
    char t[16];
    memcpy(t, p, w);
    t[w] = 0;
    return atol(t);
}
static void convert_v1(const char *from, DBHANDLE out)
{
    char name[PATH_MAX], h[42], key[DB_KEYMAX + 1], data[DB_DATAMAX + 1];
    snprintf(name, sizeof name, "%s.idx", from);
    FILE *idx = fopen(name, "r");
    snprintf(name, sizeof name, "%s.dat", from);
    int dat = open(name, O_RDONLY);
    if (idx == NULL || dat < 0 || lock_reg(fileno(idx), F_SETLKW, F_RDLCK, 0, SEEK_SET, 0) < 0)
        err_sys("%s", from);
    if (fseek(idx, 138 * 10 + 1, SEEK_SET) != 0) err_sys("seek");
    while (fread(h, 1, sizeof h, idx) == sizeof h) {
        long klen = num(h + 10, 4), off = num(h + 14, 12), dlen = num(h + 26, 6), cap = num(h + 32, 4);
        if (klen < 0 || klen > cap || cap > DB_KEYMAX || dlen < 0 || dlen > DB_DATAMAX ||
            fread(key, 1, cap + 1, idx) != (size_t)cap + 1)
            err_quit("corrupt index");
        key[klen] = 0;
        if (strspn(key, " ") == (size_t)klen) continue;     /* freed record */
        if (pread(dat, data, dlen, off) != dlen) err_sys("data");
        data[dlen] = 0;
        if (db_store(out, key, data, DB_INSERT) != 0) err_quit("cannot store %s", key);
    }
    fclose(idx);
    close(dat);
}
int main(int argc, char *argv[])
{
    int old = argc > 1 && strcmp(argv[1], "-1") == 0;
    if (argc - old != 4) err_quit("usage: ex20_10 [-1] from to nhash");
    char **a = argv + old;
    if (strcmp(a[1], a[2]) == 0) err_quit("source and destination must differ");
    DBHANDLE in = NULL;
    if (!old && (in = db_open(a[1], O_RDONLY)) == NULL) err_sys("%s", a[1]);
    DBHANDLE out = db_create(a[2], atoi(a[3]), FILE_MODE);
    if (out == NULL) err_sys("%s", a[2]);
    if (old) {
        convert_v1(a[1], out);
    } else {
        char key[DB_KEYMAX + 1], *data;
        while ((data = db_nextrec(in, key)) != NULL)
            if (db_store(out, key, data, DB_INSERT) != 0) err_quit("cannot store %s", key);
        db_close(in);
    }
    db_close(out);
    return 0;
}
