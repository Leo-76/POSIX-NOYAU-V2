/* rewinddir - POSIX.1-2024, <dirent.h> */
#include "px_dirent.h"

void px_rewinddir(px_DIR *d)
{
    px_seekdir(d, 0);
}
