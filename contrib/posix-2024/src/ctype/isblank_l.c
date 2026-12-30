/* isblank_l - POSIX.1-2024, <ctype.h> */
#include "px_ctype.h"

/* C/POSIX locale only: the locale argument is ignored. */
int px_isblank_l(int c, locale_t loc)
{
    (void)loc;
    return px_isblank(c);
}
