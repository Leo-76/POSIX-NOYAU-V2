/* Ex. 8.7: opendir sets close-on-exec, open does not */
#include "apue.h"
#include <dirent.h>
int main(void)
{
    DIR *dp = opendir("/");
    int fd = open("/", O_RDONLY);
    if (dp == NULL || fd < 0)
        err_sys("open /");
    printf("opendir: close-on-exec %s\n", fcntl(dirfd(dp), F_GETFD) & FD_CLOEXEC ? "set" : "clear");
    printf("open:    close-on-exec %s\n", fcntl(fd, F_GETFD) & FD_CLOEXEC ? "set" : "clear");
    return 0;
}
