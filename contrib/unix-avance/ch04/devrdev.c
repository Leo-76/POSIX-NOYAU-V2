/* Fig 4.25: print st_dev and st_rdev */
#include "apue.h"
#include <sys/sysmacros.h>
int main(int argc, char *argv[])
{
    for (int i = 1; i < argc; i++) {
        struct stat st;
        printf("%s: ", argv[i]);
        if (stat(argv[i], &st) < 0) {
            err_ret("stat error");
            continue;
        }
        printf("dev = %u/%u", major(st.st_dev), minor(st.st_dev));
        if (S_ISCHR(st.st_mode) || S_ISBLK(st.st_mode))
            printf(" (%s) rdev = %u/%u", S_ISCHR(st.st_mode) ? "character" : "block",
                   major(st.st_rdev), minor(st.st_rdev));
        printf("\n");
    }
    return 0;
}
