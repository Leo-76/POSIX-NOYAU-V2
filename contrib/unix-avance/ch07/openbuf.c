/* Fig 7.14 done right: the stream buffer must outlive the function */
#include "apue.h"
static FILE *open_data(const char *path)
{
    static char databuf[BUFSIZ];        /* not an automatic array */
    FILE *fp = fopen(path, "r");
    if (fp != NULL && setvbuf(fp, databuf, _IOLBF, sizeof databuf) != 0) {
        fclose(fp);
        fp = NULL;
    }
    return fp;
}
int main(int argc, char *argv[])
{
    FILE *fp = open_data(argc > 1 ? argv[1] : "/etc/hostname");
    char line[MAXLINE];
    if (fp == NULL)
        err_sys("open error");
    while (fgets(line, sizeof line, fp) != NULL)
        fputs(line, stdout);
    fclose(fp);
    return 0;
}
