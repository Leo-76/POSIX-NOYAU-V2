/* Ex. 14.10 and 14.11: close the input after mmap; watch its access time */
#include "apue.h"
#include <sys/mman.h>
int main(int argc, char *argv[])
{
    if (argc != 3) err_quit("usage: ex14_11 from to");
    struct stat st, after;
    int in = open(argv[1], O_RDONLY);
    if (in < 0 || fstat(in, &st) < 0 || st.st_size == 0) err_sys("%s", argv[1]);
    char *src = mmap(0, st.st_size, PROT_READ, MAP_PRIVATE, in, 0);
    if (src == MAP_FAILED) err_sys("mmap");
    close(in);                                  /* the mapping stays valid */
    int out = open(argv[2], O_WRONLY | O_CREAT | O_TRUNC, FILE_MODE);
    if (out < 0 || writen(out, src, st.st_size) != st.st_size) err_sys("%s", argv[2]);
    if (stat(argv[1], &after) < 0) err_sys("stat");
    printf("copied after close; access time %s\n",
           after.st_atime != st.st_atime ? "updated" : "unchanged (mount options such as relatime)");
    return 0;
}
