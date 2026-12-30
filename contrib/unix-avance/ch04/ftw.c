/* Fig 4.22: count the files of a hierarchy by type */
#include "apue.h"
#include <dirent.h>
static long reg, dir, blk, chr, fifo, slink, sock, tot;

/* walk with *at() calls: no path buffer to overflow */
static void walk(int parent, const char *name)
{
    struct stat st;
    if (fstatat(parent, name, &st, AT_SYMLINK_NOFOLLOW) < 0) {
        err_ret("stat error for %s", name);
        return;
    }
    tot++;
    switch (st.st_mode & S_IFMT) {
    case S_IFREG:  reg++; break;
    case S_IFBLK:  blk++; break;
    case S_IFCHR:  chr++; break;
    case S_IFIFO:  fifo++; break;
    case S_IFLNK:  slink++; break;
    case S_IFSOCK: sock++; break;
    case S_IFDIR:  dir++; break;
    }
    if (!S_ISDIR(st.st_mode))
        return;
    int fd = openat(parent, name, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
    DIR *dp = fd < 0 ? NULL : fdopendir(fd);
    if (dp == NULL) {
        err_ret("can't read directory %s", name);
        if (fd >= 0)
            close(fd);
        return;
    }
    for (struct dirent *d; (d = readdir(dp)) != NULL; )
        if (strcmp(d->d_name, ".") != 0 && strcmp(d->d_name, "..") != 0)
            walk(dirfd(dp), d->d_name);
    closedir(dp);
}

int main(int argc, char *argv[])
{
    if (argc != 2)
        err_quit("usage: ftw <starting-pathname>");
    walk(AT_FDCWD, argv[1]);
    const char *label[] = { "regular files", "directories", "block special", "char special",
                            "FIFOs", "symbolic links", "sockets" };
    long n[] = { reg, dir, blk, chr, fifo, slink, sock };
    for (int i = 0; i < 7; i++)
        printf("%-15s = %7ld, %5.2f %%\n", label[i], n[i], tot ? n[i] * 100.0 / tot : 0);
    return 0;
}
