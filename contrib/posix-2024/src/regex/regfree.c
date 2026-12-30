/* regfree - POSIX.1-2024, <regex.h> */
#include <stdlib.h>
#include "px_regex.h"
#include "program.h"

void px_regfree(px_regex_t *preg)
{
    struct px_program *pg = preg->re_program;

    if (pg != NULL) {
        free(pg->code);
        free(pg->sets);
        free(pg);
    }
    preg->re_program = NULL;
}
