/* ntohl - POSIX.1-2024, <arpa/inet.h> */
#include "px_inet.h"
#include <string.h>

uint32_t px_ntohl(uint32_t v)
{
    unsigned char b[4];

    memcpy(b, &v, sizeof b);
    return (uint32_t)b[0] << 24 | (uint32_t)b[1] << 16 | (uint32_t)b[2] << 8 | b[3];
}
