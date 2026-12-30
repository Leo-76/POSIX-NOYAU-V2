/* Ex. 4.11: walk a tree with chdir, using file names instead of paths */
#include "apue.h"
#include <dirent.h>
static long nfiles, ndirs;
static void walk(const char *name)
{
    struct stat st;
    if (lstat(name, &st) < 0) { err_ret("lstat %s", name); return; }
    if (!S_ISDIR(st.st_mode)) { nfiles++; return; }
    ndirs++;
    int back = open(".", O_RDONLY | O_DIRECTORY);   /* safer than chdir("..") */
    if (back < 0 || chdir(name) < 0) {
        err_ret("chdir %s", name);
        if (back >= 0) close(back);
        return;
    }
    DIR *dp = opendir(".");
    if (dp != NULL) {
        for (struct dirent *d; (d = readdir(dp)) != NULL; )
            if (strcmp(d->d_name, ".") != 0 && strcmp(d->d_name, "..") != 0)
                walk(d->d_name);
        closedir(dp);
    }
    if (fchdir(back) < 0)
        err_sys("cannot return to parent");
    close(back);
}
int main(int argc, char *argv[])
{
    struct timespec a, b;
    clock_gettime(CLOCK_MONOTONIC, &a);
    walk(argc > 1 ? argv[1] : ".");
    clock_gettime(CLOCK_MONOTONIC, &b);
    printf("%ld directories, %ld other files, %.3f s\n", ndirs, nfiles,
           (b.tv_sec - a.tv_sec) + (b.tv_nsec - a.tv_nsec) / 1e9);
    return 0;
}
