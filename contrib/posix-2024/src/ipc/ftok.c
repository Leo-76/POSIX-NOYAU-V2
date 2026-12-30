/* ftok - POSIX.1-2024, <sys/ipc.h> */
#include "px_ipc.h"
#include <errno.h>
#include <stdarg.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>

key_t px_ftok(const char *path, int id)
{
    struct stat st;

    if (stat(path, &st) != 0)
        return (key_t)-1;
    return (key_t)(((unsigned)(id & 0xff) << 24) | ((st.st_dev & 0xff) << 16) | (st.st_ino & 0xffff));
}
