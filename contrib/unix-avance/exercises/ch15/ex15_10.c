/* Ex. 15.10: read and write access to a FIFO without opening it O_RDWR */
#include "apue.h"
int main(void)
{
    char dir[] = "/tmp/ex1510XXXXXX", path[64], buf[8] = "";
    if (mkdtemp(dir) == NULL) err_sys("mkdtemp");
    snprintf(path, sizeof path, "%s/fifo", dir);
    if (mkfifo(path, 0600) < 0) err_sys("mkfifo");
    int rd = open(path, O_RDONLY | O_NONBLOCK);     /* succeeds with no writer */
    int wr = open(path, O_WRONLY);                  /* succeeds: there is a reader */
    if (rd < 0 || wr < 0) err_sys("open");
    clr_fl(rd, O_NONBLOCK);
    if (write(wr, "ping", 4) != 4 || read(rd, buf, 4) != 4) err_sys("io");
    printf("round trip: %s\n", buf);
    unlink(path);
    rmdir(dir);
    return 0;
}
