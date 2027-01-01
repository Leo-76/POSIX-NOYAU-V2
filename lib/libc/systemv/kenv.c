/* kenv(2) : quatre arguments, le dernier dans r10 */
#include <kenv.h>
int kenv(int action, const char *name, char *value, int len)
{
    long r;
    register long r10 __asm__("r10") = len;
    if (len < 0) { errno = EINVAL; return -1; }
    __asm__ volatile("int $0x80" : "=a"(r) : "a"((long)SYS_kenv), "D"((long)action), "S"(name), "d"(value), "r"(r10)
                     : "memory", "rcx", "r11");
    if (r < 0 && r > -4096) { errno = (int)-r; return -1; }
    return (int)r;
}
