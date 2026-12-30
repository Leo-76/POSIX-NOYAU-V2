/* Fig 5.15: where a memory stream puts its null bytes */
#include "apue.h"
#define BSZ 48
int main(void)
{
    char buf[BSZ];
    memset(buf, 'a', BSZ - 2);
    buf[BSZ - 2] = 0;
    buf[BSZ - 1] = 'X';
    FILE *fp = fmemopen(buf, BSZ, "w+");
    if (fp == NULL)
        err_sys("fmemopen failed");
    printf("after open:  \"%s\"\n", buf);
    fputs("hello, world", fp);
    printf("before flush: len %zu\n", strlen(buf));
    fflush(fp);
    printf("after flush: len %zu \"%s\"\n", strlen(buf), buf);
    memset(buf, 'b', BSZ - 2);
    buf[BSZ - 2] = 0;
    fputs("hello, world", fp);
    fseek(fp, 0, SEEK_SET);
    printf("after seek:  len %zu \"%s\"\n", strlen(buf), buf);
    memset(buf, 'c', BSZ - 2);
    buf[BSZ - 2] = 0;
    fputs("hello, world", fp);
    fclose(fp);
    printf("after close: len %zu\n", strlen(buf));
    return 0;
}
