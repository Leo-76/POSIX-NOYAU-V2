/* Ex. 3.6: O_APPEND, lseek, read and write */
#include "apue.h"
int main(void)
{
    char name[] = "/tmp/ex36XXXXXX", buf[16] = "";
    int tmp = mkstemp(name);
    if (tmp < 0 || write(tmp, "0123456789", 10) != 10)
        err_sys("setup");
    close(tmp);
    int fd = open(name, O_RDWR | O_APPEND);
    if (fd < 0 || lseek(fd, 2, SEEK_SET) != 2 || read(fd, buf, 3) != 3)
        err_sys("read");
    printf("read at offset 2: %.3s\n", buf);
    if (lseek(fd, 0, SEEK_SET) != 0 || write(fd, "ab", 2) != 2)
        err_sys("write");
    ssize_t n = pread(fd, buf, sizeof buf - 1, 0);
    buf[n > 0 ? n : 0] = 0;
    printf("file after write at offset 0: %s\n", buf);
    unlink(name);
    return 0;
}
