#ifndef PX_FLOAT_H
#define PX_FLOAT_H

/* Correctly rounded (to nearest, ties to even) parser shared by strto{f,d,ld}.
 * mant_dig, min_exp and max_exp are the <float.h> values of the target type. */
long double px_parse_float(const char *s, char **end, int mant_dig,
                           int min_exp, int max_exp);

#endif
