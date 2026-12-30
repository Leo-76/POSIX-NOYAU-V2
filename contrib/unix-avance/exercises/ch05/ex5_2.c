/* Ex. 5.2: fgets and fputs with a four byte buffer */
#include "apue.h"
int main(void)
{
    char buf[4];
    int calls = 0;
    while (fgets(buf, sizeof buf, stdin) != NULL) {
        calls++;
        if (fputs(buf, stdout) == EOF)
            err_sys("output error");
    }
    fprintf(stderr, "%d calls to fgets\n", calls);
    return 0;
}
