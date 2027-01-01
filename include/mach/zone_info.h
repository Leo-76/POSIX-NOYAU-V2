/* les reserves du noyau (host_zone_info) ; non compatible binaire avec Mach ni XNU */
#ifndef MACH_ZONE_INFO_H
#define MACH_ZONE_INFO_H
#include "mach_host.h"

#define ZONE_NOMBRE 5
struct zone_info {
    char nom[24];
    unsigned long taille;           /* octets d'un element, 0 si non compte */
    unsigned long total, pris;      /* elements prevus, elements occupes */
};
/* count : places dans zones a l'entree, zones ecrites a la sortie */
kern_return_t host_zone_info(host_t, struct zone_info *zones, mach_msg_type_number_t *count);
#endif
