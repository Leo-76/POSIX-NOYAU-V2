/* sysconf - POSIX.1-2024, <unistd.h> */
#include "px_process.h"
#include <errno.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <limits.h>
#include <sched.h>
#include <stdio.h>
#include <sys/auxv.h>
#include <sys/resource.h>
#include <sys/sysinfo.h>

long px_sysconf(int name)
{
    struct rlimit r;
    struct sysinfo info;
    cpu_set_t cpus;

    switch (name) {
    case _SC_ARG_MAX:
        if (getrlimit(RLIMIT_STACK, &r) == 0 && r.rlim_cur != RLIM_INFINITY)
            return r.rlim_cur / 4 > 131072 ? (long)(r.rlim_cur / 4) : 131072;
        return 131072;
    case _SC_CHILD_MAX:
        return getrlimit(RLIMIT_NPROC, &r) == 0 && r.rlim_cur != RLIM_INFINITY ? (long)r.rlim_cur : -1;
    case _SC_OPEN_MAX:
        return getrlimit(RLIMIT_NOFILE, &r) == 0 && r.rlim_cur != RLIM_INFINITY ? (long)r.rlim_cur : -1;
    case _SC_CLK_TCK:       return (long)getauxval(AT_CLKTCK);
    case _SC_PAGESIZE:      return (long)getauxval(AT_PAGESZ);
    case _SC_NGROUPS_MAX:   return 65536;
    case _SC_STREAM_MAX:    return FOPEN_MAX;
    case _SC_HOST_NAME_MAX: return HOST_NAME_MAX;
    case _SC_LOGIN_NAME_MAX: return LOGIN_NAME_MAX;
    case _SC_TTY_NAME_MAX:  return 32;
    case _SC_LINE_MAX:      return 2048;
    case _SC_RE_DUP_MAX:    return 32767;
    case _SC_IOV_MAX:       return 1024;
    case _SC_SYMLOOP_MAX:   return -1;
    case _SC_TZNAME_MAX:    return -1;
    case _SC_JOB_CONTROL:
    case _SC_SAVED_IDS:     return 1;
    case _SC_VERSION:
    case _SC_2_VERSION:     return 200809L;
    case _SC_NPROCESSORS_CONF:
    case _SC_NPROCESSORS_ONLN:
        return sched_getaffinity(0, sizeof cpus, &cpus) == 0 ? CPU_COUNT(&cpus) : 1;
    case _SC_PHYS_PAGES:
    case _SC_AVPHYS_PAGES:
        if (sysinfo(&info) != 0)
            return -1;
        return (long)((name == _SC_PHYS_PAGES ? info.totalram : info.freeram)
                      * (unsigned long long)info.mem_unit / getauxval(AT_PAGESZ));
    default:
        errno = EINVAL;
        return -1;
    }
}
