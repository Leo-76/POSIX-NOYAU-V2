/* ntohs - POSIX.1-2024, <arpa/inet.h> */
#include "px_inet.h"
#include <string.h>

uint16_t px_ntohs(uint16_t v)
{
    unsigned char b[2];

    memcpy(b, &v, sizeof b);
    return (uint16_t)(b[0] << 8 | b[1]);
}
