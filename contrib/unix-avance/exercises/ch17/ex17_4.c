/* Ex. 17.4: buf_args without a fixed limit on the number of arguments */
#include "apue.h"
static int buf_args_dyn(char *buf, int (*func)(int, char **))
{
    char **argv = NULL, *save;
    int argc = 0, cap = 0;
    for (char *p = strtok_r(buf, " \t\n", &save); ; p = strtok_r(NULL, " \t\n", &save)) {
        if (argc == cap) {
            char **more = realloc(argv, (cap = cap ? cap * 2 : 8) * sizeof *argv);
            if (more == NULL) { free(argv); return -1; }
            argv = more;
        }
        argv[argc] = p;
        if (p == NULL) break;
        argc++;
    }
    int rc = argc ? func(argc, argv) : -1;
    free(argv);
    return rc;
}
static int count(int argc, char **argv)
{
    printf("%d arguments, last %s\n", argc, argv[argc - 1]);
    return 0;
}
int main(void)
{
    char line[4096] = "";
    for (int i = 0; i < 500; i++)
        sprintf(line + strlen(line), "a%d ", i);
    return buf_args_dyn(line, count) != 0;
}
