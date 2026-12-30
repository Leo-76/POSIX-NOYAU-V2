#ifndef PX_DIR_H
#define PX_DIR_H

#include <stddef.h>

struct px_dir {
    int fd;
    size_t pos, len;            /* read position and bytes held in buf */
    long long tell;             /* kernel offset of the next entry */
    _Alignas(8) char buf[8192];
};

#endif
