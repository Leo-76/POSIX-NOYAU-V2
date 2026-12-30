/* fwrite - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include <stdint.h>
#include "internal.h"

size_t px_fwrite(const void *restrict data, size_t size, size_t n, px_FILE *restrict f)
{
    size_t done;

    if (size == 0 || n == 0 || n > SIZE_MAX / size)
        return 0;
    px_flockfile(f);
    done = px_io_write(f, data, size * n);
    px_funlockfile(f);
    return done / size;
}
