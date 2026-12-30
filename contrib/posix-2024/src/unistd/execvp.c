/* execvp - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* Scripts without a "#!" line are handed to the shell. */
static int run(const char *path, char *const argv[])
{
    size_t n = 0;

    px_execve(path, argv, environ);
    if (errno != ENOEXEC)
        return -1;
    while (argv[n] != NULL)
        n++;
    {
        char *sh[n + 3];
        size_t k = 2;

        sh[0] = "sh";
        sh[1] = (char *)path;
        for (size_t i = 1; i < n; i++)
            sh[k++] = argv[i];
        sh[k] = NULL;
        px_execve("/bin/sh", sh, environ);
    }
    return -1;
}

int px_execvp(const char *file, char *const argv[])
{
    const char *path = getenv("PATH");
    char full[PATH_MAX];
    int denied = 0;

    if (*file == '\0') {
        errno = ENOENT;
        return -1;
    }
    if (strchr(file, '/') != NULL)
        return run(file, argv);
    if (path == NULL)
        path = "/bin:/usr/bin";
    for (;;) {
        size_t n = strcspn(path, ":");

        /* an empty entry means the current directory */
        if ((size_t)snprintf(full, sizeof full, "%.*s%s%s", (int)n, path, n ? "/" : "", file)
            < sizeof full) {
            run(full, argv);
            if (errno == EACCES)
                denied = 1;
            else if (errno != ENOENT && errno != ENOTDIR)
                return -1;
        }
        if (path[n] == '\0')
            break;
        path += n + 1;
    }
    errno = denied ? EACCES : ENOENT;
    return -1;
}
