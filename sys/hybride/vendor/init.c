/* Premier programme du Linux de vendor/linux : dit qui tourne, puis eteint la machine. */
#include <stdio.h>
#include <sys/mount.h>
#include <sys/reboot.h>
#include <sys/utsname.h>
#include <unistd.h>

int main(void)
{
    struct utsname u;
    mount("proc", "/proc", "proc", 0, "");
    if (!uname(&u)) printf("\nINIT : %s %s (%s) a demarre\n", u.sysname, u.release, u.machine);
    FILE *f = fopen("/proc/version", "r");
    char t[256];
    if (f && fgets(t, sizeof t, f)) printf("INIT : %s", t);
    fflush(stdout);
    sync();
    reboot(RB_POWER_OFF);
    return 0;
}
