/* Fig 14.27: copy a file with memory mapped I/O */
#include "apue.h"
#include <sys/mman.h>
#define COPYINCR (16 * 1024 * 1024)
int main(int argc, char *argv[])
{
    if (argc != 3)
        err_quit("usage: mcopy <fromfile> <tofile>");
    int in = open(argv[1], O_RDONLY), out = open(argv[2], O_RDWR | O_CREAT | O_TRUNC, FILE_MODE);
    struct stat st;
    if (in < 0 || out < 0 || fstat(in, &st) < 0)
        err_sys("can't open");
    if (ftruncate(out, st.st_size) < 0)
        err_sys("ftruncate error");
    for (off_t off = 0; off < st.st_size; ) {
        size_t n = st.st_size - off > COPYINCR ? COPYINCR : (size_t)(st.st_size - off);
        void *src = mmap(0, n, PROT_READ, MAP_SHARED, in, off);
        void *dst = mmap(0, n, PROT_READ | PROT_WRITE, MAP_SHARED, out, off);
        if (src == MAP_FAILED || dst == MAP_FAILED)
            err_sys("mmap error");
        memcpy(dst, src, n);
        munmap(src, n);
        munmap(dst, n);
        off += (off_t)n;
    }
    return 0;
}
