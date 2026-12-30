/* Fig 4.23/4.24: chdir then getcwd */
#include "apue.h"
int main(int argc, char *argv[])
{
    if (chdir(argc > 1 ? argv[1] : "/tmp") < 0)
        err_sys("chdir failed");
    size_t size;
    char *p = path_alloc(&size);
    if (getcwd(p, size) == NULL)
        err_sys("getcwd failed");
    printf("cwd = %s\n", p);
    free(p);
    return 0;
}
