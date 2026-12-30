/* Fig 4.16: an unlinked file lives until it is closed */
#include "apue.h"
int main(int argc, char *argv[])
{
    const char *name = argc > 1 ? argv[1] : "tempfile";
    if (open(name, O_RDWR) < 0)
        err_sys("open error");
    if (unlink(name) < 0)
        err_sys("unlink error");
    printf("file unlinked\n");
    fflush(stdout);
    sleep(argc > 2 ? atoi(argv[2]) : 15);
    printf("done\n");
    return 0;
}
