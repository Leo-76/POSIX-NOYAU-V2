/* Ex. 4.13: change only one of the two times (utimensat and UTIME_OMIT) */
#include "apue.h"
int main(int argc, char *argv[])
{
    if (argc != 3 || (strcmp(argv[1], "-a") != 0 && strcmp(argv[1], "-m") != 0))
        err_quit("usage: ex4_13 -a|-m file");
    struct timespec t[2] = { { 0, UTIME_OMIT }, { 0, UTIME_OMIT } };
    t[argv[1][1] == 'm'].tv_nsec = UTIME_NOW;
    if (utimensat(AT_FDCWD, argv[2], t, 0) < 0)
        err_sys("utimensat");
    return 0;
}
