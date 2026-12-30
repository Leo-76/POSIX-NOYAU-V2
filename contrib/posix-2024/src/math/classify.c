/* Classification from the bits of the encodings. */
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "px_math.h"
#include "core.h"

static int classify(int exponent, int max, uint64_t fraction)
{
    if (exponent == max)
        return fraction != 0 ? FP_NAN : FP_INFINITE;
    if (exponent == 0)
        return fraction != 0 ? FP_SUBNORMAL : FP_ZERO;
    return FP_NORMAL;
}

int px_classify_f(float x)
{
    uint32_t u;

    memcpy(&u, &x, sizeof u);
    return classify((int)(u >> 23 & 0xff), 0xff, u & 0x7fffff);
}

int px_classify_d(double x)
{
    uint64_t u;

    memcpy(&u, &x, sizeof u);
    return classify((int)(u >> 52 & 0x7ff), 0x7ff, u & 0xfffffffffffffULL);
}

int px_classify_l(long double x)
{
    union px_ld u = {.f = x};
    int e = u.b.se & 0x7fff;

    /* the integer bit is explicit */
    return classify(e, 0x7fff, e == 0 ? u.b.m : u.b.m & ~(1ULL << 63));
}

int px_signbit_f(float x) { return __builtin_signbitf(x) != 0; }
int px_signbit_d(double x) { return __builtin_signbit(x) != 0; }
int px_signbit_l(long double x) { return __builtin_signbitl(x) != 0; }
