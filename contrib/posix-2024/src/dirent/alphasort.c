/* alphasort - POSIX.1-2024, <dirent.h> */
#include "px_dirent.h"
#include <string.h>

int px_alphasort(const struct dirent **a, const struct dirent **b)
{
    return strcoll((*a)->d_name, (*b)->d_name);
}
