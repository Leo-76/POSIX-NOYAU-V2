/* fnmatch - POSIX.1-2024, <fnmatch.h> */
#include "px_fnmatch.h"
#include <ctype.h>
#include <string.h>

/* Returns 1 if c is in the bracket expression at p (just after '['), 0 if not,
 * -1 if it is not a valid expression; *end is set past the closing ']'. */
static int bracket(const char *p, unsigned char c, int flags, const char **end)
{
    static const struct { const char *name; int (*test)(int); } classes[] = {
        {"alnum", isalnum}, {"alpha", isalpha}, {"blank", isblank}, {"cntrl", iscntrl},
        {"digit", isdigit}, {"graph", isgraph}, {"lower", islower}, {"print", isprint},
        {"punct", ispunct}, {"space", isspace}, {"upper", isupper}, {"xdigit", isxdigit},
    };
    int negate = *p == '!' || *p == '^', found = 0, first = 1;

    p += negate;
    for (; first || *p != ']'; first = 0) {
        unsigned char low, high;

        if (*p == '\0')
            return -1;
        if (p[0] == '[' && p[1] == ':') {
            const char *close = strstr(p + 2, ":]");

            if (close != NULL) {
                size_t len = (size_t)(close - p - 2);

                for (size_t i = 0; i < sizeof classes / sizeof *classes; i++)
                    if (strlen(classes[i].name) == len && memcmp(classes[i].name, p + 2, len) == 0)
                        found |= classes[i].test(c) != 0;
                p = close + 2;
                continue;
            }
        }
        if (*p == '\\' && !(flags & FNM_NOESCAPE) && p[1] != '\0')
            p++;
        low = high = (unsigned char)*p++;
        if (p[0] == '-' && p[1] != ']' && p[1] != '\0') {
            p++;
            if (*p == '\\' && !(flags & FNM_NOESCAPE) && p[1] != '\0')
                p++;
            high = (unsigned char)*p++;
        }
        found |= c >= low && c <= high;
    }
    *end = p + 1;
    return found != negate;
}

/* A period that only an explicit '.' in the pattern may match. */
static int hidden(const char *s, const char *start, int flags)
{
    return (flags & FNM_PERIOD) && *s == '.'
        && (s == start || ((flags & FNM_PATHNAME) && s[-1] == '/'));
}

int px_fnmatch(const char *pattern, const char *string, int flags)
{
    const char *p = pattern, *s = string, *star_p = NULL, *star_s = NULL;

    for (;;) {
        if (*p == '*') {
            if (hidden(s, string, flags))
                return FNM_NOMATCH;
            star_p = ++p;
            star_s = s;
            continue;
        }
        if (*s == '\0') {
            if (*p == '\0')
                return 0;
        } else if (*p != '\0') {
            const char *next = p + 1;
            int slash = (flags & FNM_PATHNAME) && *s == '/';
            int ok;

            if (*p == '?') {
                ok = !slash && !hidden(s, string, flags);
            } else if (*p == '[') {
                int r = bracket(p + 1, (unsigned char)*s, flags, &next);

                if (r < 0) {
                    next = p + 1;
                    ok = *s == '[';
                } else {
                    ok = r && !slash && !hidden(s, string, flags);
                }
            } else {
                const char *lit = p;

                if (*p == '\\' && !(flags & FNM_NOESCAPE)) {
                    lit = p + 1;
                    next = p + 2;
                    if (*lit == '\0')
                        return FNM_NOMATCH;
                }
                ok = *lit == *s;
            }
            if (ok) {
                p = next;
                s++;
                continue;
            }
        }
        /* mismatch: let the last '*' take one more character */
        if (star_p == NULL || *star_s == '\0' || ((flags & FNM_PATHNAME) && *star_s == '/'))
            return FNM_NOMATCH;
        p = star_p;
        s = ++star_s;
    }
}
