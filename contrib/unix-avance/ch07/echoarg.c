/* Fig 7.4: echo the command line arguments */
#include "apue.h"
int main(int argc, char *argv[])
{
    for (int i = 0; i < argc; i++)
        printf("argv[%d]: %s\n", i, argv[i]);
    return 0;
}
