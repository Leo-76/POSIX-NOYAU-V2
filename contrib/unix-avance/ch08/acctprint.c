/* Fig 8.29: print fields of the process accounting file */
#include "apue.h"
#include <sys/acct.h>
static unsigned long comp(comp_t c)        /* 13-bit mantissa, base-8 exponent */
{
    unsigned long v = c & 017777;
    for (int e = c >> 13; e > 0; e--)
        v *= 8;
    return v;
}
int main(int argc, char *argv[])
{
    if (argc != 2)
        err_quit("usage: acctprint filename");
    FILE *fp = fopen(argv[1], "r");
    if (fp == NULL)
        err_sys("can't open %s", argv[1]);
    struct acct_v3 a;
    while (fread(&a, sizeof a, 1, fp) == 1)
        printf("%-*.*s e = %6.0f, chars = %7lu, stat = %3u: %c %c %c %c\n",
               ACCT_COMM, ACCT_COMM, a.ac_comm, a.ac_etime, comp(a.ac_io), a.ac_exitcode,
               a.ac_flag & AFORK ? 'F' : ' ', a.ac_flag & ASU ? 'S' : ' ',
               a.ac_flag & ACORE ? 'D' : ' ', a.ac_flag & AXSIG ? 'X' : ' ');
    if (ferror(fp))
        err_sys("read error");
    return 0;
}
