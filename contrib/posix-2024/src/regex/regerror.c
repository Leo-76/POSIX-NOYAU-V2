/* regerror - POSIX.1-2024, <regex.h> */
#include <string.h>
#include "px_regex.h"

size_t px_regerror(int errcode, const px_regex_t *restrict preg, char *restrict buf, size_t size)
{
    static const struct { int code; const char *text; } table[] = {
        {REG_NOMATCH, "No match"}, {REG_BADPAT, "Invalid regular expression"},
        {REG_ECOLLATE, "Invalid collating element"}, {REG_ECTYPE, "Invalid character class"},
        {REG_EESCAPE, "Trailing backslash"}, {REG_ESUBREG, "Invalid back-reference"},
        {REG_EBRACK, "Unmatched bracket"}, {REG_EPAREN, "Unmatched parenthesis"},
        {REG_EBRACE, "Unmatched brace"}, {REG_BADBR, "Invalid repetition count"},
        {REG_ERANGE, "Invalid range end"}, {REG_ESPACE, "Out of memory or too complex"},
        {REG_BADRPT, "Nothing to repeat"},
    };
    const char *text = "Unknown error";
    size_t n;

    (void)preg;
    for (size_t i = 0; i < sizeof table / sizeof *table; i++)
        if (table[i].code == errcode)
            text = table[i].text;
    n = strlen(text) + 1;
    if (size != 0) {
        size_t copy = n < size ? n : size - 1;

        memcpy(buf, text, copy);
        buf[copy < size ? copy : size - 1] = '\0';
    }
    return n;
}
