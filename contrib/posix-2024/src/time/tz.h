#ifndef PX_TZ_H
#define PX_TZ_H

#include <time.h>

struct px_offset {
    long gmtoff;
    int isdst;
    const char *name;
};

/* The offset in effect at instant t, under the TZ environment variable. */
struct px_offset px_tz_at(long long t);

#endif
