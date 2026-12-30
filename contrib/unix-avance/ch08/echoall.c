/* Fig 8.17: echo all arguments and environment strings */
#include "apue.h"
extern char **environ;
int main(int argc, char *argv[])
{
    for (int i = 0; i < argc; i++)
        printf("argv[%d]: %s\n", i, argv[i]);
    for (char **p = environ; *p; p++)
        printf("%s\n", *p);
    return 0;
}
