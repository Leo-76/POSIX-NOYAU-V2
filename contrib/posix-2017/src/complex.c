/* <complex.h> in extended precision. Uses the textbook identities: accurate for ordinary
 * arguments, but Annex G special values (infinities, signed zeros) are not all honoured. */
#include <complex.h>
#include <math.h>

typedef long double ld;
typedef long double complex C;

ld creall(C z) { return __real__ z; }
ld cimagl(C z) { return __imag__ z; }
C conjl(C z) { return CMPLXL(creall(z), -cimagl(z)); }
ld cabsl(C z) { return hypotl(creall(z), cimagl(z)); }
ld cargl(C z) { return atan2l(cimagl(z), creall(z)); }
C cprojl(C z) { return isinf(creall(z)) || isinf(cimagl(z)) ? CMPLXL(INFINITY, copysignl(0, cimagl(z))) : z; }
C cexpl(C z) {
    ld r = expl(creall(z)), y = cimagl(z);
    return y == 0 ? CMPLXL(r, y) : CMPLXL(r * cosl(y), r * sinl(y));
}
C clogl(C z) { return CMPLXL(logl(cabsl(z)), cargl(z)); }
C csqrtl(C z) {
    ld a = creall(z), b = cimagl(z);
    if (a == 0 && b == 0) return CMPLXL(0, b);
    ld t = sqrtl((fabsl(a) + hypotl(a, b)) / 2);
    if (a >= 0) return CMPLXL(t, b / (2 * t));
    return CMPLXL(fabsl(b) / (2 * t), copysignl(t, b));
}
C cpowl(C a, C b) {
    if (creall(b) == 0 && cimagl(b) == 0) return 1;
    if (creall(a) == 0 && cimagl(a) == 0) return 0;
    return cexpl(b * clogl(a));
}
C csinhl(C z) { ld x = creall(z), y = cimagl(z); return CMPLXL(sinhl(x) * cosl(y), coshl(x) * sinl(y)); }
C ccoshl(C z) { ld x = creall(z), y = cimagl(z); return CMPLXL(coshl(x) * cosl(y), sinhl(x) * sinl(y)); }
C ctanhl(C z) {
    ld x = creall(z), y = cimagl(z);
    if (fabsl(x) > 22) return CMPLXL(copysignl(1, x), 4 * expl(-2 * fabsl(x)) * sinl(y) * cosl(y));
    ld d = coshl(2 * x) + cosl(2 * y);
    return CMPLXL(sinhl(2 * x) / d, sinl(2 * y) / d);
}
static C muli(C z) { return CMPLXL(-cimagl(z), creall(z)); }
static C divi(C z) { return CMPLXL(cimagl(z), -creall(z)); }
C csinl(C z) { return divi(csinhl(muli(z))); }
C ccosl(C z) { return ccoshl(muli(z)); }
C ctanl(C z) { return divi(ctanhl(muli(z))); }
C casinhl(C z) {
    if (creall(z) < 0) return -casinhl(-z);
    return clogl(z + csqrtl(z * z + 1));
}
C casinl(C z) { return divi(casinhl(muli(z))); }
C cacosl(C z) { C s = casinl(z); return CMPLXL(1.57079632679489661923132169163975144L - creall(s), -cimagl(s)); }
C cacoshl(C z) { return 2 * clogl(csqrtl((z + 1) / 2) + csqrtl((z - 1) / 2)); }
C catanhl(C z) { return (clogl(1 + z) - clogl(1 - z)) / 2; }
C catanl(C z) { return divi(catanhl(muli(z))); }
