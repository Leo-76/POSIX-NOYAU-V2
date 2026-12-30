/* gethostname - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <string.h>
#include <sys/utsname.h>

int px_gethostname(char *name, size_t size)
{
    struct utsname u;

    if (uname(&u) != 0)
        return -1;
    if (size != 0) {
        strncpy(name, u.nodename, size - 1);
        name[size - 1] = '\0';
    }
    return 0;
}
