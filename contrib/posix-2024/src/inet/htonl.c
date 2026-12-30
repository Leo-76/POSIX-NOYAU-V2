/* htonl - POSIX.1-2024, <arpa/inet.h> */
#include "px_inet.h"
#include <string.h>

uint32_t px_htonl(uint32_t v)
{
    unsigned char b[4] = {(unsigned char)(v >> 24), (unsigned char)(v >> 16),
                          (unsigned char)(v >> 8), (unsigned char)v};
    uint32_t r;

    memcpy(&r, b, sizeof r);
    return r;
}
