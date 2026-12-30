/* Fig 18.12-18.16: ctermid, isatty and ttyname from their definitions */
#include "apue.h"
#include <dirent.h>
static char *my_ctermid(char *s)
{
    static char buf[L_ctermid];
    return strcpy(s ? s : buf, "/dev/tty");
}
static int my_isatty(int fd)
{
    struct termios t;
    return tcgetattr(fd, &t) == 0;
}
/* find the character special file with the same device number */
static int search(const char *dir, dev_t rdev, int depth, char *out, size_t size)
{
    DIR *dp = opendir(dir);
    if (dp == NULL)
        return 0;
    int found = 0;
    for (struct dirent *d; !found && (d = readdir(dp)) != NULL; ) {
        if (d->d_name[0] == '.' || strcmp(d->d_name, "fd") == 0 || strncmp(d->d_name, "std", 3) == 0)
            continue;
        char path[PATH_MAX];
        struct stat st;
        snprintf(path, sizeof path, "%s/%s", dir, d->d_name);
        if (lstat(path, &st) < 0)
            continue;
        if (S_ISCHR(st.st_mode) && st.st_rdev == rdev) {
            snprintf(out, size, "%s", path);
            found = 1;
        } else if (S_ISDIR(st.st_mode) && depth > 0) {
            found = search(path, rdev, depth - 1, out, size);
        }
    }
    closedir(dp);
    return found;
}
static char *my_ttyname(int fd)
{
    static char name[PATH_MAX];
    struct stat st;
    if (!my_isatty(fd) || fstat(fd, &st) < 0 || !S_ISCHR(st.st_mode))
        return NULL;
    /* pseudo terminals first: they are what we usually want */
    if (search("/dev/pts", st.st_rdev, 0, name, sizeof name) ||
        search("/dev", st.st_rdev, 2, name, sizeof name))
        return name;
    return NULL;
}
int main(void)
{
    printf("ctermid: %s\n", my_ctermid(NULL));
    for (int fd = 0; fd < 3; fd++) {
        char *name = my_isatty(fd) ? my_ttyname(fd) : NULL;
        printf("fd %d: %s\n", fd, my_isatty(fd) ? (name ? name : "(unknown tty)") : "not a tty");
    }
    return 0;
}
