/* valeurs du noyau designees par un nom (« kern.hostname »), lues ou changees par l'appel sysctl */
#include "k.h"
#include "mach/mach_host.h"

char nom_machine[64] = "noyau";
static char nom_domaine[64];          /* domaine NIS : vide tant qu'on ne le pose pas */

enum { KERN_OSTYPE, KERN_OSRELEASE, KERN_VERSION, KERN_HOSTNAME, KERN_BOOTTIME, KERN_MAXPROC, KERN_OPENFILES,
       HW_MACHINE, HW_NCPU, HW_PAGESIZE, HW_PHYSMEM, HW_MEMSIZE, VM_PAGE_COUNT, VM_PAGE_FREE_COUNT, VFS_NUMVNODES, KERN_DOMAINNAME,
       KERN_ARGMAX, KERN_NGROUPS, KERN_HZ, KERN_MAXFILES, KERN_MAXFILESPERPROC, KERN_MAXTHREADS, VM_LOADAVG,
       HW_BYTEORDER, HW_MODEL,
       VM_SWAP_TOTAL, VM_SWAP_FREE, VM_SWAPOUTS, VM_SWAPINS, N };
static const char *const noms[N] = {
    "kern.ostype", "kern.osrelease", "kern.version", "kern.hostname", "kern.boottime", "kern.maxproc", "kern.openfiles",
    "hw.machine", "hw.ncpu", "hw.pagesize", "hw.physmem", "hw.memsize", "vm.page_count", "vm.page_free_count", "vfs.numvnodes",
    "kern.domainname", "kern.argmax", "kern.ngroups", "kern.hz", "kern.maxfiles", "kern.maxfilesperproc",
    "kern.maxthreads", "vm.loadavg", "hw.byteorder", "hw.model",
    "vm.swap_pages", "vm.swap_free_pages", "vm.swapouts", "vm.swapins" };

static void texte(struct sysctl_val *v, const char *t) { strlcpy(v->val, t, sizeof v->val); }
static void nombre(struct sysctl_val *v, u64 n)
{
    char t[24]; int i = 23;
    t[i] = 0;
    do t[--i] = '0' + n % 10; while (n /= 10);
    texte(v, t + i);
    v->nombre = 1;
}
/* "1.02 0.55 0.10" : les moyennes sur 1, 5 et 15 minutes */
static void charge(struct sysctl_val *v)
{
    struct host_load_info h;
    charge_lit(&h);
    int n = 0;
    for (int k = 0; k < 3; k++) {
        u32 x = h.avenrun[k] / 10;              /* en centiemes */
        char t[12]; int i = 11;
        t[i] = 0;
        t[--i] = '0' + x % 10; t[--i] = '0' + x / 10 % 10; t[--i] = '.'; x /= 100;
        do t[--i] = '0' + x % 10; while (x /= 10);
        if (k) v->val[n++] = ' ';
        strlcpy(v->val + n, t + i, sizeof v->val - n);
        n += (int)strlen(t + i);
    }
}
/* le nom du processeur, tel que CPUID le donne */
static void modele(struct sysctl_val *v)
{
    u32 r[13] = { 0 }, max, b, c, d;
    __asm__ volatile("cpuid" : "=a"(max), "=b"(b), "=c"(c), "=d"(d) : "a"(0x80000000u));
    if (max >= 0x80000004u)
        for (u32 i = 0; i < 3; i++)
            __asm__ volatile("cpuid" : "=a"(r[4 * i]), "=b"(r[4 * i + 1]), "=c"(r[4 * i + 2]), "=d"(r[4 * i + 3])
                             : "a"(0x80000002u + i));
    const char *t = (const char *)r;
    while (*t == ' ') t++;
    texte(v, *t ? t : "x86_64");
}
static void lit(int k, struct sysctl_val *v)
{
    strlcpy(v->nom, noms[k], sizeof v->nom);
    v->modifiable = k == KERN_HOSTNAME || k == KERN_DOMAINNAME;
    switch (k) {
    case KERN_OSTYPE: texte(v, "POSIX-NOYAU"); break;
    case KERN_OSRELEASE: texte(v, "0.1"); break;
    case KERN_VERSION: texte(v, "pedagogique"); break;
    case KERN_HOSTNAME: texte(v, nom_machine); break;
    case KERN_DOMAINNAME: texte(v, nom_domaine); break;
    case KERN_BOOTTIME: nombre(v, heure_boot); break;
    case KERN_MAXPROC: nombre(v, NPROC); break;
    case KERN_OPENFILES: nombre(v, nb_fichiers()); break;
    case HW_MACHINE: texte(v, "x86_64"); break;
    case HW_NCPU: nombre(v, 1); break;
    case HW_PAGESIZE: nombre(v, PAGE); break;
    case HW_PHYSMEM: case HW_MEMSIZE: nombre(v, pages_totales() * PAGE); break;
    case VM_PAGE_COUNT: nombre(v, pages_totales()); break;
    case VM_PAGE_FREE_COUNT: nombre(v, pages_libres()); break;
    case VM_SWAP_TOTAL: case VM_SWAP_FREE: case VM_SWAPOUTS: case VM_SWAPINS: {
        u64 x[4];
        echange_etat(&x[0], &x[1], &x[2], &x[3]);
        nombre(v, x[k - VM_SWAP_TOTAL]);
        break;
    }
    case VFS_NUMVNODES: nombre(v, fs_nb_inodes()); break;
    case KERN_ARGMAX: nombre(v, ARG_MAX); break;
    case KERN_NGROUPS: nombre(v, NGROUPS_MAX); break;
    case KERN_HZ: nombre(v, HZ); break;
    case KERN_MAXFILES: nombre(v, NFILE); break;
    case KERN_MAXFILESPERPROC: nombre(v, OPEN_MAX); break;
    case KERN_MAXTHREADS: nombre(v, NFIL); break;
    case VM_LOADAVG: charge(v); break;
    case HW_BYTEORDER: nombre(v, 1234); break;
    case HW_MODEL: modele(v); break;
    }
}

/* adresse : un struct sysctl_val ; rang >= 0 le choisit, -1 son champ nom ; neuf : nouvelle valeur ou 0 */
long sys_sysctl(u64 adresse, long rang, u64 neuf)
{
    struct sysctl_val v;
    if (rang < -1) return -EINVAL;
    if (rang == -1) {
        if (copyin(&v, adresse, sizeof v)) return -EFAULT;
        v.nom[sizeof v.nom - 1] = 0;
        for (rang = 0; rang < N && strcmp(noms[rang], v.nom); rang++) { }
    }
    if (rang >= N) return -ENOENT;
    if (neuf) {
        if (rang != KERN_HOSTNAME && rang != KERN_DOMAINNAME) return -EPERM;
        if (cur->euid) return -EPERM;
        char t[sizeof nom_machine];
        for (u64 i = 0; ; i++) {
            if (i == sizeof t) return -ENAMETOOLONG;
            if (copyin(t + i, neuf + i, 1)) return -EFAULT;
            if (!t[i]) break;
        }
        if (rang == KERN_DOMAINNAME) strlcpy(nom_domaine, t, sizeof nom_domaine);   /* vide : efface */
        else if (!t[0]) return -EINVAL;
        else strlcpy(nom_machine, t, sizeof nom_machine);
    }
    memset(&v, 0, sizeof v);
    lit(rang, &v);
    return copyout(adresse, &v, sizeof v) ? -EFAULT : 0;
}
