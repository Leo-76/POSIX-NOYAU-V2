/* mkdtemp - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <errno.h>
#include <string.h>
#include <sys/stat.h>
#include "temp.h"

char *px_mkdtemp(char *tmpl)
{
    size_t len = strlen(tmpl);

    for (int attempt = 0; attempt < 100; attempt++) {
        if (attempt > 0)
            memcpy(tmpl + len - 6, "XXXXXX", 6);
        if (px_fill_template(tmpl) != 0)
            return NULL;
        if (mkdir(tmpl, 0700) == 0)
            return tmpl;
        if (errno != EEXIST)
            break;
    }
    return NULL;
}
