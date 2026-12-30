/* Ex. 4.16: a directory tree deeper than PATH_MAX */
#include "apue.h"
int main(void)
{
    char root[] = "/tmp/ex416XXXXXX", name[201];
    memset(name, 'd', 200);
    name[200] = 0;
    if (mkdtemp(root) == NULL || chdir(root) < 0)
        err_sys("setup");
    int depth = 0;
    for (; depth < 25; depth++)
        if (mkdir(name, 0700) < 0 || chdir(name) < 0)
            err_sys("level %d", depth);
    char *cwd = getcwd(NULL, 0);       /* glibc allocates what is needed */
    if (cwd == NULL)
        printf("depth %d, getcwd failed: %s\n", depth, strerror(errno));
    else
        printf("depth %d, pathname of %zu bytes (PATH_MAX %d)\n", depth, strlen(cwd), PATH_MAX);
    free(cwd);
    while (depth-- > 0)
        if (chdir("..") < 0 || rmdir(name) < 0)
            err_sys("cleanup");
    if (chdir("/") < 0 || rmdir(root) < 0)
        err_sys("cleanup");
    return 0;
}
