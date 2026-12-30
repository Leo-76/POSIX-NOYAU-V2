/* Fig 4.3: print the type of each file */
#include "apue.h"
int main(int argc, char *argv[])
{
    for (int i = 1; i < argc; i++) {
        struct stat st;
        printf("%s: ", argv[i]);
        if (lstat(argv[i], &st) < 0) {
            err_ret("lstat error");
            continue;
        }
        puts(S_ISREG(st.st_mode) ? "regular" : S_ISDIR(st.st_mode) ? "directory" :
             S_ISCHR(st.st_mode) ? "character special" : S_ISBLK(st.st_mode) ? "block special" :
             S_ISFIFO(st.st_mode) ? "fifo" : S_ISLNK(st.st_mode) ? "symbolic link" :
             S_ISSOCK(st.st_mode) ? "socket" : "unknown mode");
    }
    return 0;
}
