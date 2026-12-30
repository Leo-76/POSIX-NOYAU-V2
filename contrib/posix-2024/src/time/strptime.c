/* strptime - POSIX.1-2024, <time.h> */
#include "px_time.h"
#include <ctype.h>
#include <string.h>
#include <strings.h>

static const char *const days[7] = {"Sunday", "Monday", "Tuesday", "Wednesday",
                                    "Thursday", "Friday", "Saturday"};
static const char *const months[12] = {"January", "February", "March", "April", "May", "June",
    "July", "August", "September", "October", "November", "December"};

/* Reads up to `width` digits into *out if the value is in [low, high]. */
static int number(const char **s, int width, int low, int high, int *out)
{
    const char *p = *s;
    int v = 0, n = 0;

    while (isspace((unsigned char)*p))
        p++;
    for (; n < width && isdigit((unsigned char)*p); n++, p++)
        v = v * 10 + (*p - '0');
    if (n == 0 || v < low || v > high)
        return 0;
    *s = p;
    *out = v;
    return 1;
}

/* Matches a full or abbreviated name, ignoring case. */
static int name(const char **s, const char *const *list, int count, int *out)
{
    for (int i = 0; i < count; i++) {
        size_t n = strlen(list[i]);

        if (strncasecmp(*s, list[i], n) != 0) {
            n = 3;
            if (strncasecmp(*s, list[i], n) != 0)
                continue;
        }
        *s += n;
        *out = i;
        return 1;
    }
    return 0;
}

struct state {
    int century, year2, hour12, pm;
};

static const char *parse(const char *s, const char *f, struct tm *tm, struct state *st)
{
    for (; *f != '\0' && s != NULL; f++) {
        int v;

        if (isspace((unsigned char)*f)) {
            while (isspace((unsigned char)*s))
                s++;
            continue;
        }
        if (*f != '%') {
            if (*s++ != *f)
                return NULL;
            continue;
        }
        f++;
        if (*f == 'E' || *f == 'O')
            f++;
        switch (*f) {
        case 'a': case 'A': if (!name(&s, days, 7, &tm->tm_wday)) return NULL; break;
        case 'b': case 'B': case 'h': if (!name(&s, months, 12, &tm->tm_mon)) return NULL; break;
        case 'c': s = parse(s, "%a %b %e %H:%M:%S %Y", tm, st); break;
        case 'C': if (!number(&s, 2, 0, 99, &st->century)) return NULL; break;
        case 'd': case 'e': if (!number(&s, 2, 1, 31, &tm->tm_mday)) return NULL; break;
        case 'D': case 'x': s = parse(s, "%m/%d/%y", tm, st); break;
        case 'H': if (!number(&s, 2, 0, 23, &tm->tm_hour)) return NULL; break;
        case 'I': if (!number(&s, 2, 1, 12, &st->hour12)) return NULL; break;
        case 'j': if (!number(&s, 3, 1, 366, &v)) return NULL; tm->tm_yday = v - 1; break;
        case 'm': if (!number(&s, 2, 1, 12, &v)) return NULL; tm->tm_mon = v - 1; break;
        case 'M': if (!number(&s, 2, 0, 59, &tm->tm_min)) return NULL; break;
        case 'n': case 't': while (isspace((unsigned char)*s)) s++; break;
        case 'p':
            if (strncasecmp(s, "am", 2) == 0)
                st->pm = 0;
            else if (strncasecmp(s, "pm", 2) == 0)
                st->pm = 1;
            else
                return NULL;
            s += 2;
            break;
        case 'r': s = parse(s, "%I:%M:%S %p", tm, st); break;
        case 'R': s = parse(s, "%H:%M", tm, st); break;
        case 'S': if (!number(&s, 2, 0, 60, &tm->tm_sec)) return NULL; break;
        case 'T': case 'X': s = parse(s, "%H:%M:%S", tm, st); break;
        case 'U': case 'W': if (!number(&s, 2, 0, 53, &v)) return NULL; break;
        case 'w': if (!number(&s, 1, 0, 6, &tm->tm_wday)) return NULL; break;
        case 'y': if (!number(&s, 2, 0, 99, &st->year2)) return NULL; break;
        case 'Y': if (!number(&s, 4, 0, 9999, &v)) return NULL; tm->tm_year = v - 1900; break;
        case '%': if (*s++ != '%') return NULL; break;
        default: return NULL;
        }
    }
    return s;
}

/* Only the fields named by the format are set. */
char *px_strptime(const char *restrict s, const char *restrict fmt, struct tm *restrict tm)
{
    struct state st = {-1, -1, -1, -1};

    s = parse(s, fmt, tm, &st);
    if (s == NULL)
        return NULL;
    if (st.century >= 0)
        tm->tm_year = st.century * 100 + (st.year2 >= 0 ? st.year2 : 0) - 1900;
    else if (st.year2 >= 0)
        tm->tm_year = st.year2 < 69 ? st.year2 + 100 : st.year2;
    if (st.hour12 >= 0)
        tm->tm_hour = st.hour12 % 12 + (st.pm == 1 ? 12 : 0);
    return (char *)s;
}
