/* Ex. 4.1: Figure 4.3 with stat: symbolic links are followed */
#include "apue.h"
int main(int argc, char *argv[])
{
    for (int i = 1; i < argc; i++) {
        struct stat st;
        printf("%s: ", argv[i]);
        if (stat(argv[i], &st) < 0) {
            printf("stat error: %s\n", strerror(errno));
            continue;
        }
        puts(S_ISREG(st.st_mode) ? "regular" : S_ISDIR(st.st_mode) ? "directory" :
             S_ISCHR(st.st_mode) ? "character special" : S_ISBLK(st.st_mode) ? "block special" :
             S_ISFIFO(st.st_mode) ? "fifo" : S_ISSOCK(st.st_mode) ? "socket" : "unknown");
    }
    return 0;
}
