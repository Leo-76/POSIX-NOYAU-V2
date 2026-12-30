/* inet_ntoa - POSIX.1-2024, <arpa/inet.h> */
#include "px_inet.h"
#include <stdio.h>

char *px_inet_ntoa(struct in_addr in)
{
    static char text[16];
    const unsigned char *b = (const unsigned char *)&in;

    snprintf(text, sizeof text, "%u.%u.%u.%u", b[0], b[1], b[2], b[3]);
    return text;
}
