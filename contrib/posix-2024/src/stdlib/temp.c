/* temp - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <errno.h>
#include <string.h>
#include <unistd.h>
#include "temp.h"

int px_fill_template(char *tmpl)
{
    static const char set[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    size_t len = strlen(tmpl);
    unsigned char r[6];

    if (len < 6 || strcmp(tmpl + len - 6, "XXXXXX") != 0) {
        errno = EINVAL;
        return -1;
    }
    if (getentropy(r, sizeof r) != 0)
        return -1;
    for (int i = 0; i < 6; i++)
        tmpl[len - 6 + i] = set[r[i] & 63];
    return 0;
}
