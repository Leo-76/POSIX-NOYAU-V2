/* sigaction - POSIX.1-2024, <signal.h> */
#include "px_signal.h"
#include <signal.h>
#include <errno.h>
#include <stddef.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <string.h>

/* Layout the kernel expects, which differs from the libc's struct sigaction. */
struct kernel_action {
    void (*handler)(int);
    unsigned long flags;
    void (*restorer)(void);
    unsigned long long mask;
};

#ifdef __x86_64__
/* Return path of a handler: the rt_sigreturn system call. */
void px_sigrestorer(void);
__asm__(".text\n"
        ".globl px_sigrestorer\n"
        ".hidden px_sigrestorer\n"
        "px_sigrestorer:\n"
        "    mov $15, %rax\n"
        "    syscall\n");
#define SA_RESTORER_FLAG 0x04000000UL
#endif

int px_sigaction(int sig, const struct sigaction *restrict act, struct sigaction *restrict old)
{
    struct kernel_action in = {0}, out = {0};

    if (act != NULL) {
        in.handler = act->sa_handler;
        in.flags = (unsigned long)(unsigned)act->sa_flags;
        memcpy(&in.mask, &act->sa_mask, sizeof in.mask);
#ifdef __x86_64__
        in.flags |= SA_RESTORER_FLAG;
        in.restorer = px_sigrestorer;
#endif
    }
    if (syscall(SYS_rt_sigaction, sig, act ? &in : NULL, old ? &out : NULL, 8) != 0)
        return -1;
    if (old != NULL) {
        memset(old, 0, sizeof *old);
        old->sa_handler = out.handler;
        old->sa_flags = (int)out.flags;
        memcpy(&old->sa_mask, &out.mask, sizeof out.mask);
    }
    return 0;
}
