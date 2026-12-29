/* aiguillage des appels de xnu/ (dans V1, il est dans l'aiguillage general du noyau) */
#include "xnu.h"

long xnu_appel(struct cadre_trap *c)
{
    uint64_t a = c->rdi, b = c->rsi, d = c->rdx;
    switch (c->rax) {
    case SYS_host_info: return sys_host_info(a, b, d);
    case SYS_mach_clock: return sys_mach_clock((int)a, (int)b, d);
    case SYS_semaphore: return sys_semaphore(a);
    case SYS_mach_task: return sys_mach_task((int)a, (unsigned)b, d);
    case SYS_mach_port: return sys_mach_port((int)a, (mach_port_t)b, d);
    case SYS_mach_msg: return sys_mach_msg(a);
    case SYS_mach_objet: return sys_mach_objet(a, b);
    case SYS_mib: return sys_mib(a, (long)b);
    }
    return -ENOSYS;
}
