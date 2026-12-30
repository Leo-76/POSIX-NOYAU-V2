/* localeconv - POSIX.1-2024, <locale.h> */
#include "px_locale.h"
#include <locale.h>
#include <errno.h>
#include <stddef.h>
#include <string.h>
#include <limits.h>

struct lconv *px_localeconv(void)
{
    static char dot[] = ".", none[] = "";
    static struct lconv c = {
        .decimal_point = dot, .thousands_sep = none, .grouping = none,
        .int_curr_symbol = none, .currency_symbol = none, .mon_decimal_point = none,
        .mon_thousands_sep = none, .mon_grouping = none, .positive_sign = none,
        .negative_sign = none, .int_frac_digits = CHAR_MAX, .frac_digits = CHAR_MAX,
        .p_cs_precedes = CHAR_MAX, .p_sep_by_space = CHAR_MAX, .n_cs_precedes = CHAR_MAX,
        .n_sep_by_space = CHAR_MAX, .p_sign_posn = CHAR_MAX, .n_sign_posn = CHAR_MAX,
        .int_p_cs_precedes = CHAR_MAX, .int_p_sep_by_space = CHAR_MAX,
        .int_n_cs_precedes = CHAR_MAX, .int_n_sep_by_space = CHAR_MAX,
        .int_p_sign_posn = CHAR_MAX, .int_n_sign_posn = CHAR_MAX,
    };

    return &c;
}
