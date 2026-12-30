/* Ex. 16.2: which stat members mean something for a socket */
#include "apue.h"
int main(void)
{
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    struct stat s;
    if (fd < 0 || fstat(fd, &s) < 0) err_sys("socket/fstat");
    printf("type %s, mode %o, dev %lu, ino %lu, nlink %lu, uid %u, gid %u, rdev %lu, "
           "size %ld, blksize %ld, blocks %ld, mtime %ld\n",
           S_ISSOCK(s.st_mode) ? "socket" : "?", (unsigned)s.st_mode & 0777,
           (unsigned long)s.st_dev, (unsigned long)s.st_ino, (unsigned long)s.st_nlink,
           (unsigned)s.st_uid, (unsigned)s.st_gid, (unsigned long)s.st_rdev, (long)s.st_size,
           (long)s.st_blksize, (long)s.st_blocks, (long)s.st_mtime);
    return 0;
}
