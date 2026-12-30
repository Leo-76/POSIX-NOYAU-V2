/* Fig 15.14: filter that lowercases, flushing at each newline */
#include "apue.h"
#include <ctype.h>
int main(void)
{
    int c;
    while ((c = getchar()) != EOF) {
        if (putchar(tolower(c)) == EOF)
            err_sys("output error");
        if (c == '\n')
            fflush(stdout);
    }
    return 0;
}
