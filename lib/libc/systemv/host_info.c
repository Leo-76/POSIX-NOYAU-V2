/* Mach : la machine hote ; un seul hote, dont le port est un nombre fixe */
#include <mach/mach_host.h>
host_t mach_host_self(void) { return 1; }
static kern_return_t demande_hote(host_t h, host_flavor_t genre, host_info_t info, mach_msg_type_number_t *n)
{
    if (h != 1 || !info || !n) return KERN_INVALID_ARGUMENT;
    int avant = errno;
    long r = S3(host_info, genre, info, *n * sizeof(int));
    if (r < 0) { errno = avant; return KERN_INVALID_ARGUMENT; }
    *n = r / sizeof(int);
    return KERN_SUCCESS;
}
kern_return_t host_info(host_t h, host_flavor_t g, host_info_t i, mach_msg_type_number_t *n)
{
    return g == HOST_BASIC_INFO ? demande_hote(h, g, i, n) : KERN_INVALID_ARGUMENT;
}
kern_return_t host_statistics(host_t h, host_flavor_t g, host_info_t i, mach_msg_type_number_t *n)
{
    return g == HOST_VM_INFO || g == HOST_LOAD_INFO || g == HOST_CPU_LOAD_INFO ? demande_hote(h, g, i, n) : KERN_INVALID_ARGUMENT;
}
