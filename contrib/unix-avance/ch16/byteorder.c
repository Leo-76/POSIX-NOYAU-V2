/* Fig 16.5: byte order of the host */
#include "apue.h"
#include <arpa/inet.h>
#include <stdint.h>
int main(void)
{
    uint32_t v = 0x04030201;
    unsigned char *p = (unsigned char *)&v;
    printf("host: %s, bytes %u %u %u %u, network value 0x%08x\n",
           p[0] == 1 ? "little-endian" : "big-endian", p[0], p[1], p[2], p[3], htonl(v));
    return 0;
}
