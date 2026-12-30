/* nl_langinfo - POSIX.1-2024, <langinfo.h>. Only the C locale exists. */
#include <langinfo.h>
#include <locale.h>
#include "px_langinfo.h"

char *px_nl_langinfo(nl_item item)
{
    static const char *const days[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
    static const char *const months[] = {"January", "February", "March", "April", "May", "June",
        "July", "August", "September", "October", "November", "December"};
    static const char *const short_days[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    static const char *const short_months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
        "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    const char *s = "";

    if (item >= DAY_1 && item <= DAY_7)
        s = days[item - DAY_1];
    else if (item >= ABDAY_1 && item <= ABDAY_7)
        s = short_days[item - ABDAY_1];
    else if (item >= MON_1 && item <= MON_12)
        s = months[item - MON_1];
    else if (item >= ABMON_1 && item <= ABMON_12)
        s = short_months[item - ABMON_1];
#ifdef ALTMON_1
    else if (item >= ALTMON_1 && item <= ALTMON_1 + 11)
        s = months[item - ALTMON_1];
#endif
    else switch (item) {
    case CODESET:    s = "ANSI_X3.4-1968"; break;
    case D_T_FMT:    s = "%a %b %e %H:%M:%S %Y"; break;
    case D_FMT:      s = "%m/%d/%y"; break;
    case T_FMT:      s = "%H:%M:%S"; break;
    case T_FMT_AMPM: s = "%I:%M:%S %p"; break;
    case AM_STR:     s = "AM"; break;
    case PM_STR:     s = "PM"; break;
    case RADIXCHAR:  s = "."; break;
    case YESEXPR:    s = "^[yY]"; break;
    case NOEXPR:     s = "^[nN]"; break;
    }
    return (char *)s;
}

char *px_nl_langinfo_l(nl_item item, locale_t loc)
{
    (void)loc;
    return px_nl_langinfo(item);
}
