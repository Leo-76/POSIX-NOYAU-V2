/* Signal names shared by sig2str and str2sig. */
#include <signal.h>
#include <stddef.h>
#include "names.h"

#define S(n) {SIG##n, #n}
const struct px_signame px_signames[] = {
    S(HUP), S(INT), S(QUIT), S(ILL), S(TRAP), S(ABRT), S(BUS), S(FPE), S(KILL), S(USR1),
    S(SEGV), S(USR2), S(PIPE), S(ALRM), S(TERM), S(CHLD), S(CONT), S(STOP), S(TSTP),
    S(TTIN), S(TTOU), S(URG), S(XCPU), S(XFSZ), S(VTALRM), S(PROF), S(WINCH), S(POLL),
    S(SYS), {0, NULL},
};
