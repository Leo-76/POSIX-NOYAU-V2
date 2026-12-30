/* mmap - POSIX.1-2024, <sys/mman.h> */
#include "px_mman.h"
#include <sys/mman.h>
#include <errno.h>
#include <unistd.h>
#include <sys/syscall.h>

void *px_mmap(void *addr, size_t len, int prot, int flags, int fd, off_t off)
{
    return (void *)syscall(SYS_mmap, addr, len, prot, flags, fd, off);
}
