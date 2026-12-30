/* Fig 4.21: truncate files but keep their access and modification times */
#include "apue.h"
int main(int argc, char *argv[])
{
    for (int i = 1; i < argc; i++) {
        struct stat st;
        if (stat(argv[i], &st) < 0) {
            err_ret("%s: stat error", argv[i]);
            continue;
        }
        int fd = open(argv[i], O_RDWR | O_TRUNC);
        if (fd < 0) {
            err_ret("%s: open error", argv[i]);
            continue;
        }
        struct timespec times[2] = { st.st_atim, st.st_mtim };
        if (futimens(fd, times) < 0)
            err_ret("%s: futimens error", argv[i]);
        close(fd);
    }
    return 0;
}
