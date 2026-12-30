/* setlocale - POSIX.1-2024, <locale.h> */
#include "px_locale.h"
#include <locale.h>
#include <errno.h>
#include <stddef.h>
#include <string.h>

/* Only the C/POSIX locale exists; "" (the environment's choice) selects it too. */
char *px_setlocale(int category, const char *name)
{
    static char current[] = "C";

    if (category < LC_CTYPE || category > LC_ALL)
        return NULL;
    if (name == NULL || *name == '\0' || strcmp(name, "C") == 0 || strcmp(name, "POSIX") == 0)
        return current;
    return NULL;
}
