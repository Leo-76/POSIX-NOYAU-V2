/* Shared integer parser behind the strto* functions. */
#ifndef PX_PARSE_H
#define PX_PARSE_H

struct px_number {
    unsigned long long magnitude;
    int negative;
    int overflow;
};

/* Sets errno to EINVAL for a bad base. *end is s when nothing was converted. */
struct px_number px_parse(const char *s, const char **end, int base);

#endif
