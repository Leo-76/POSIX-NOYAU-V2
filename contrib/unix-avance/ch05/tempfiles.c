/* Fig 5.12: temporary files (tmpfile; mkdtemp replaces tmpnam) */
#include "apue.h"
int main(void)
{
    char dir[] = "/tmp/apueXXXXXX", line[MAXLINE];
    if (mkdtemp(dir) == NULL)
        err_sys("mkdtemp error");
    printf("temporary directory: %s\n", dir);
    rmdir(dir);
    FILE *fp = tmpfile();
    if (fp == NULL)
        err_sys("tmpfile error");
    fputs("one line of output\n", fp);
    rewind(fp);
    if (fgets(line, sizeof line, fp) == NULL)
        err_sys("fgets error");
    fputs(line, stdout);
    return 0;
}
