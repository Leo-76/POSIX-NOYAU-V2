/* Fig 14.20: ROT-13 filter with ordinary read and write */
#include "apue.h"
int main(void)
{
    unsigned char buf[4096];
    ssize_t n;
    while ((n = read(0, buf, sizeof buf)) > 0) {
        for (ssize_t i = 0; i < n; i++) {
            unsigned char c = buf[i];
            if (c >= 'a' && c <= 'z') buf[i] = 'a' + (c - 'a' + 13) % 26;
            else if (c >= 'A' && c <= 'Z') buf[i] = 'A' + (c - 'A' + 13) % 26;
        }
        if (writen(1, buf, n) != n)
            err_sys("write failed");
    }
    if (n < 0)
        err_sys("read failed");
    return 0;
}
