/* Fig 5.11: how the standard streams are buffered (glibc) */
#include "apue.h"
#include <stdio_ext.h>
static void show(const char *name, FILE *fp)
{
    size_t size = __fbufsize(fp);
    printf("stream = %s, %s, buffer size = %zu\n", name,
           __flbf(fp) ? "line buffered" : size <= 1 ? "unbuffered" : "fully buffered", size);
}
int main(void)
{
    fputs("enter any character\n", stdout);
    if (getchar() == EOF)
        err_sys("getchar error");
    fputs("one line to standard error\n", stderr);
    show("stdin", stdin);
    show("stdout", stdout);
    show("stderr", stderr);
    FILE *fp = fopen("/etc/passwd", "r");
    if (fp == NULL || getc(fp) == EOF)
        err_sys("cannot read /etc/passwd");
    show("/etc/passwd", fp);
    return 0;
}
