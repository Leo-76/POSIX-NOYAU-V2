/* informations sur la machine, a la maniere de Mach ; non compatible binaire avec Mach ni XNU */
#ifndef MACH_HOST_H
#define MACH_HOST_H
typedef int kern_return_t, host_t, host_flavor_t;
typedef unsigned int natural_t, mach_msg_type_number_t;
typedef int *host_info_t;
#define KERN_SUCCESS 0
#define KERN_INVALID_ARGUMENT 4
#define KERN_FAILURE 5
#define HOST_BASIC_INFO 1
#define HOST_VM_INFO 2
#define HOST_LOAD_INFO 3
#define HOST_CPU_LOAD_INFO 4
#define LOAD_SCALE 1000
#define CPU_STATE_USER 0
#define CPU_STATE_SYSTEM 1
#define CPU_STATE_IDLE 2
#define CPU_STATE_NICE 3
#define CPU_STATE_MAX 4
struct host_cpu_load_info { natural_t cpu_ticks[CPU_STATE_MAX]; };    /* tics depuis le demarrage */
#define HOST_CPU_LOAD_INFO_COUNT ((mach_msg_type_number_t)(sizeof(struct host_cpu_load_info) / sizeof(int)))
struct host_load_info { natural_t avenrun[3], mach_factor[3]; };   /* en milliemes : 1, 5, 15 minutes */
struct host_basic_info { natural_t max_cpus, avail_cpus; unsigned long long memory_size; };
struct vm_statistics {
    natural_t free_count, active_count;     /* pages libres, pages prises */
    natural_t faults;                       /* defauts de page recus */
    natural_t pageins;                      /* pages lues d'un fichier a la suite d'un defaut */
    natural_t zero_fill_count;              /* pages donnees remplies de zeros */
    natural_t releases;                     /* pages rendues */
    natural_t fork_copies;                  /* pages recopiees par fork */
};
/* les tailles se comptent en entiers, comme le veut l'usage de Mach */
#define HOST_BASIC_INFO_COUNT ((mach_msg_type_number_t)(sizeof(struct host_basic_info) / sizeof(int)))
#define HOST_VM_INFO_COUNT ((mach_msg_type_number_t)(sizeof(struct vm_statistics) / sizeof(int)))
#define HOST_LOAD_INFO_COUNT ((mach_msg_type_number_t)(sizeof(struct host_load_info) / sizeof(int)))
host_t mach_host_self(void);
kern_return_t host_info(host_t, host_flavor_t, host_info_t, mach_msg_type_number_t *);
kern_return_t host_statistics(host_t, host_flavor_t, host_info_t, mach_msg_type_number_t *);
#endif
