/* confstr - POSIX.1-2024, <unistd.h> */
#include "px_process.h"
#include <errno.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <string.h>

size_t px_confstr(int name, char *buf, size_t len)
{
    const char *value;
    size_t need;

    if (name == _CS_PATH)
        value = "/bin:/usr/bin";
    else if (name >= _CS_POSIX_V6_ILP32_OFF32_CFLAGS && name <= _CS_POSIX_V6_LPBIG_OFFBIG_LINTFLAGS)
        value = "";
    else {
        errno = EINVAL;
        return 0;
    }
    need = strlen(value) + 1;
    if (len != 0 && buf != NULL) {
        size_t n = need < len ? need : len;

        memcpy(buf, value, n - 1);
        buf[n - 1] = '\0';
    }
    return need;
}
