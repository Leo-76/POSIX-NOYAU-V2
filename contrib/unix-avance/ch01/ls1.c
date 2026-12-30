/* Fig 1.3: list the names in a directory */
#include "apue.h"
#include <dirent.h>
int main(int argc, char *argv[])
{
    if (argc != 2)
        err_quit("usage: ls1 directory_name");
    DIR *dp = opendir(argv[1]);
    if (dp == NULL)
        err_sys("can't open %s", argv[1]);
    for (struct dirent *d; (d = readdir(dp)) != NULL; )
        puts(d->d_name);
    closedir(dp);
    return 0;
}
