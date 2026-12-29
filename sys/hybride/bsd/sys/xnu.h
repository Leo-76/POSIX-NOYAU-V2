/* commun aux appels Mach et XNU */
#ifndef XNU_H
#define XNU_H
#include "compat.h"

long xnu_appel(struct cadre_trap *c);
void clock_init(void);
void host_horloge(void);
void charge_lit(struct host_load_info *c);
void ipc_port_fin(int pid);
void semaphore_fin(int pid);
int  semaphore_objet(int i, struct mach_objet *o);
int  vm_region_suivante(struct espace *e, struct region_info *r);    /* la premiere a partir de r->adresse */

void kqueue_oublie(struct fichier *f);
long sys_kqueue(void), sys_kevent(int, uint64_t, int, uint64_t, int, long);
long sys_host_info(uint64_t, uint64_t, uint64_t), sys_mach_clock(int, int, uint64_t), sys_semaphore(uint64_t),
     sys_mach_task(int, unsigned, uint64_t), sys_mach_port(int, mach_port_t, uint64_t), sys_mach_msg(uint64_t),
     sys_mach_objet(uint64_t, uint64_t), sys_mib(uint64_t, long);
#endif
