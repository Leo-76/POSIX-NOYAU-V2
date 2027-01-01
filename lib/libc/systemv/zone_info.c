/* Mach : les reserves du noyau */
#include <mach/zone_info.h>
kern_return_t host_zone_info(host_t h, struct zone_info *z, mach_msg_type_number_t *n)
{
    if (h != 1 || !z || !n) return KERN_INVALID_ARGUMENT;
    int avant = errno;
    long r = S3(zone_info, z, *n, 0);
    if (r < 0) { errno = avant; return KERN_INVALID_ARGUMENT; }
    *n = r;
    return KERN_SUCCESS;
}
