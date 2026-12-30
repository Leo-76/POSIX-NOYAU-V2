/* inet_ntop - POSIX.1-2024, <arpa/inet.h> */
#include "px_inet.h"
#include <errno.h>
#include <stdio.h>
#include <string.h>

const char *px_inet_ntop(int af, const void *restrict src, char *restrict dst, socklen_t size)
{
    const unsigned char *b = src;
    char out[INET6_ADDRSTRLEN];
    int n = 0;

    if (af == AF_INET) {
        sprintf(out, "%d.%d.%d.%d", b[0], b[1], b[2], b[3]);
    } else if (af == AF_INET6) {
        unsigned w[8];
        int best = -1, best_len = 1, words = 8;

        for (int i = 0; i < 8; i++)
            w[i] = (unsigned)b[2 * i] << 8 | b[2 * i + 1];
        /* IPv4-mapped and IPv4-compatible addresses end in dotted form */
        if (!w[0] && !w[1] && !w[2] && !w[3] && !w[4]
            && (w[5] == 0xffff || (w[5] == 0 && w[6] != 0)))
            words = 6;
        for (int i = 0; i < words;) {          /* longest run of zeros, at least two */
            int j = i;

            while (j < words && w[j] == 0)
                j++;
            if (j - i > best_len) {
                best = i;
                best_len = j - i;
            }
            i = j > i ? j : i + 1;
        }
        for (int i = 0; i < words; i++) {
            if (i == best) {
                n += sprintf(out + n, "::");
                i += best_len - 1;
                continue;
            }
            n += sprintf(out + n, "%s%x", n > 0 && out[n - 1] != ':' ? ":" : "", w[i]);
        }
        if (words == 6)
            sprintf(out + n, "%s%d.%d.%d.%d", out[n - 1] != ':' ? ":" : "",
                    b[12], b[13], b[14], b[15]);
    } else {
        errno = EAFNOSUPPORT;
        return NULL;
    }
    if (strlen(out) >= size) {
        errno = ENOSPC;
        return NULL;
    }
    return strcpy(dst, out);
}
