/* htons - POSIX.1-2024, <arpa/inet.h> */
#include "px_inet.h"
#include <string.h>

uint16_t px_htons(uint16_t v)
{
    unsigned char b[2] = {(unsigned char)(v >> 8), (unsigned char)v};
    uint16_t r;

    memcpy(&r, b, sizeof r);
    return r;
}
