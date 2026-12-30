/* fchmodat - POSIX.1-2024, <sys/stat.h> */
#include "px_stat.h"
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>

int px_fchmodat(int fd, const char *path, mode_t mode, int flag)
{
    if (flag == 0)
        return (int)syscall(SYS_fchmodat, fd, path, mode);
    /* Linux cannot change the mode of a symbolic link */
    struct stat st;

    if (flag != AT_SYMLINK_NOFOLLOW) {
        errno = EINVAL;
        return -1;
    }
    if (px_fstatat(fd, path, &st, flag) != 0)
        return -1;
    if (S_ISLNK(st.st_mode)) {
        errno = EOPNOTSUPP;
        return -1;
    }
    return (int)syscall(SYS_fchmodat, fd, path, mode);
}
