/* Fig 3.1: is standard input seekable? */
#include "apue.h"
int main(void)
{
    puts(lseek(STDIN_FILENO, 0, SEEK_CUR) == -1 ? "cannot seek" : "seek OK");
    return 0;
}
