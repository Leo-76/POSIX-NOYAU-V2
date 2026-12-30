/* Fig 15.19: the same with stdio, which needs line buffering on pipes */
#include "apue.h"
int main(void)
{
    char line[MAXLINE];
    int a, b;
    if (setvbuf(stdin, NULL, _IOLBF, 0) != 0 || setvbuf(stdout, NULL, _IOLBF, 0) != 0)
        err_sys("setvbuf error");
    while (fgets(line, MAXLINE, stdin) != NULL) {
        if (sscanf(line, "%d%d", &a, &b) == 2)
            printf("%lld\n", (long long)a + b);
        else
            printf("invalid args\n");
    }
    return 0;
}
