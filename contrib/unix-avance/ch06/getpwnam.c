/* Fig 6.2: getpwnam written with the sequential functions */
#include "apue.h"
#include <pwd.h>
static struct passwd *my_getpwnam(const char *name)
{
    struct passwd *p;
    setpwent();
    while ((p = getpwent()) != NULL && strcmp(p->pw_name, name) != 0)
        ;
    endpwent();
    return p;
}
int main(int argc, char *argv[])
{
    struct passwd *p = my_getpwnam(argc > 1 ? argv[1] : "root");
    if (p == NULL)
        err_quit("no such user");
    printf("%s uid=%d gid=%d home=%s shell=%s\n", p->pw_name, (int)p->pw_uid,
           (int)p->pw_gid, p->pw_dir, p->pw_shell);
    return 0;
}
