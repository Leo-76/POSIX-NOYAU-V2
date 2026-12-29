/* strstr - POSIX.1-2024, <string.h> */
#include "px_string.h"

char *px_strstr(const char *hay, const char *needle)
{
    return px_memmem(hay, px_strlen(hay), needle, px_strlen(needle));
}
