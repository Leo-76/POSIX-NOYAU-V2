/* Ex. 5.1: setbuf written with setvbuf */
#include "apue.h"
static void my_setbuf(FILE *fp, char *buf)
{
    int mode = buf == NULL ? _IONBF : isatty(fileno(fp)) ? _IOLBF : _IOFBF;
    setvbuf(fp, buf, mode, buf == NULL ? 0 : BUFSIZ);
}
int main(void)
{
    static char buf[BUFSIZ];
    my_setbuf(stdout, buf);
    puts("buffered through setvbuf");
    my_setbuf(stderr, NULL);
    fputs("unbuffered\n", stderr);
    return 0;
}
