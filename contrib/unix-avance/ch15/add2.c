/* Fig 15.17: coprocess that adds two numbers, unbuffered I/O */
#include "apue.h"
int main(void)
{
    char line[MAXLINE];
    ssize_t n;
    int a, b;
    while ((n = read(STDIN_FILENO, line, MAXLINE - 1)) > 0) {
        line[n] = 0;
        if (sscanf(line, "%d%d", &a, &b) == 2)
            snprintf(line, sizeof line, "%lld\n", (long long)a + b);
        else
            strcpy(line, "invalid args\n");
        n = (ssize_t)strlen(line);
        if (writen(STDOUT_FILENO, line, n) != n)
            err_sys("write error");
    }
    return 0;
}
