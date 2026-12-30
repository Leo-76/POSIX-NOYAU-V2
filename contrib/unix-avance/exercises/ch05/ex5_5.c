/* Ex. 5.5: fsync on a standard I/O stream: fflush first, then fsync(fileno) */
#include "apue.h"
static int stream_sync(FILE *fp)
{
    return fflush(fp) == EOF ? -1 : fsync(fileno(fp));
}
int main(int argc, char *argv[])
{
    FILE *fp = fopen(argc > 1 ? argv[1] : "synced.txt", "w");
    if (fp == NULL || fputs("on disk\n", fp) == EOF || stream_sync(fp) < 0)
        err_sys("write and sync");
    fclose(fp);
    puts("synced");
    return 0;
}
