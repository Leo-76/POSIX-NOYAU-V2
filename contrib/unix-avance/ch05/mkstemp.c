/* Fig 5.13: mkstemp needs a writable template */
#include "apue.h"
int main(void)
{
    char name[] = "/tmp/dirXXXXXX";
    int fd = mkstemp(name);
    if (fd < 0)
        err_sys("can't create temp file");
    struct stat st;
    if (stat(name, &st) < 0)
        err_sys("stat error");
    printf("temp name = %s, mode %o\n", name, (unsigned)st.st_mode & 07777);
    close(fd);
    unlink(name);
    return 0;
}
