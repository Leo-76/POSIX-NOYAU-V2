/* getlogin_r - POSIX.1-2024, <unistd.h> */
#include "px_process.h"
#include <errno.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include "px_pwd.h"

/* The login name of the audit session, as recorded by the kernel. */
int px_getlogin_r(char *name, size_t size)
{
    char text[32], buf[4096];
    struct passwd pw, *found;
    ssize_t n;
    int fd, saved = errno, error;
    unsigned long uid;

    fd = open("/proc/self/loginuid", O_RDONLY | O_CLOEXEC);
    n = fd < 0 ? -1 : read(fd, text, sizeof text - 1);
    if (fd >= 0)
        close(fd);
    errno = saved;
    if (n <= 0)
        return ENXIO;
    text[n] = '\0';
    uid = strtoul(text, NULL, 10);
    if (uid == 4294967295UL)
        return ENXIO;                   /* no login session */
    error = px_getpwuid_r((uid_t)uid, &pw, buf, sizeof buf, &found);
    errno = saved;
    if (error != 0)
        return error;
    if (found == NULL)
        return ENXIO;
    if (strlen(pw.pw_name) >= size)
        return ERANGE;
    strcpy(name, pw.pw_name);
    return 0;
}
