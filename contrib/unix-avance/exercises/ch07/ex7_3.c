/* Ex. 7.3: see argv from any function, without passing it around (Linux) */
#include "apue.h"
static void show_args(void)
{
    FILE *fp = fopen("/proc/self/cmdline", "r");
    if (fp == NULL)
        err_sys("cmdline");
    char *arg = NULL;
    size_t cap = 0;
    for (int i = 0; getdelim(&arg, &cap, 0, fp) > 0; i++)
        printf("arg %d: %s\n", i, arg);
    free(arg);
    fclose(fp);
}
int main(void) { show_args(); return 0; }
