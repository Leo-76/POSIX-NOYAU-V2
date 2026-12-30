/* Fig 3.2: create a file with a hole */
#include "apue.h"
int main(int argc, char *argv[])
{
    int fd = creat(argc > 1 ? argv[1] : "file.hole", FILE_MODE);
    if (fd < 0)
        err_sys("creat error");
    if (write(fd, "abcdefghij", 10) != 10)
        err_sys("write error");
    if (lseek(fd, 16384, SEEK_SET) == -1)
        err_sys("lseek error");
    if (write(fd, "ABCDEFGHIJ", 10) != 10)
        err_sys("write error");
    return 0;
}
