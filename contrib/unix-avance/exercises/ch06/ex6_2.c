/* Ex. 6.1 and 6.2: the encrypted password lives in the shadow file (root) */
#include "apue.h"
#include <shadow.h>
int main(int argc, char *argv[])
{
    const char *name = argc > 1 ? argv[1] : "root";
    errno = 0;
    struct spwd *s = getspnam(name);
    if (s == NULL)
        err_quit("getspnam(%s): %s", name, errno ? strerror(errno) : "no entry");
    /* never print the hash itself */
    printf("%s: hash of %zu characters, last changed on day %ld\n", s->sp_namp,
           strlen(s->sp_pwdp), s->sp_lstchg);
    return 0;
}
