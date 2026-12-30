/* Ex. 4.6: cp that keeps holes: blocks of zeros are skipped, not written */
#include "apue.h"
int main(int argc, char *argv[])
{
    if (argc != 3)
        err_quit("usage: ex4_6 from to");
    struct stat st, dst;
    int in = open(argv[1], O_RDONLY);
    if (in < 0 || fstat(in, &st) < 0)
        err_sys("%s", argv[1]);
    if (stat(argv[2], &dst) == 0 && dst.st_dev == st.st_dev && dst.st_ino == st.st_ino)
        err_quit("source and destination are the same file");
    int out = open(argv[2], O_WRONLY | O_CREAT | O_TRUNC, st.st_mode & 0777);
    if (out < 0)
        err_sys("%s", argv[2]);
    static char buf[4096], zero[4096];
    ssize_t n;
    off_t total = 0;
    while ((n = readn(in, buf, sizeof buf)) > 0) {
        if (memcmp(buf, zero, n) == 0) {
            if (lseek(out, n, SEEK_CUR) < 0)
                err_sys("lseek");
        } else if (writen(out, buf, n) != n) {
            err_sys("write");
        }
        total += n;
    }
    if (n < 0 || ftruncate(out, total) < 0)     /* a trailing hole */
        err_sys("copy");
    return 0;
}
