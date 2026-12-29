/* Processus.
 * - numeros, parente, zombies, orphelins, signaux : import/bsd43/processus (BSD43-Mecanismes) ;
 * - choix du processus : import/bsd43/ordonnanceur (files de priorite a retroaction) ;
 * ici : espaces d'adressage, piles noyau, changement de contexte, chargement ELF.
 * Le noyau n'est pas preemptible : interruptions masquees sauf en mode utilisateur et au repos. */
#include "proc.h"
#include "compat.h"

extern void changer(uint64_t *ancien, uint64_t nouveau);
extern void retour_trap(void);

struct table table;
struct ordo ordo;
struct kproc procs[PMAX], *courant;
static struct kproc oisif;
static int pid_de[NPROC];
int pid_courant;

void proc_init(void) { pr_init(&table); ordo_init(&ordo); courant = &oisif; }

void commuter(void)
{
    struct kproc *n = &oisif, *a = courant;
    if (ordo.courant >= 0) n = &procs[pid_de[ordo.courant]];
    if (n == a) return;
    courant = n;
    pid_courant = n == &oisif ? 0 : (int)(n - procs);
    esp_active(n->esp);
    if (n->pile) trap_pile_noyau((uint64_t)n->pile + PILE_NOYAU);
    changer(&a->ksp, n->ksp);
}
void dormir(const void *canal) { ordo_dort(&ordo, canal); commuter(); }
void reveiller(const void *canal) { ordo_reveille(&ordo, canal); }
void proc_horloge(void) { ordo_tic(&ordo); }

_Noreturn void proc_oisif(void)
{
    for (;;) {
        commuter();
        __asm__ volatile("sti; hlt; cli");
    }
}

/* la pile noyau d'un nouveau processus : de quoi "revenir" d'un changer() puis d'un trap */
static struct cadre_trap *prepare_pile(struct kproc *k)
{
    struct cadre_trap *c = (struct cadre_trap *)(k->pile + PILE_NOYAU) - 1;
    uint64_t *p = (uint64_t *)c;
    *--p = (uint64_t)retour_trap;
    for (int i = 0; i < 6; i++) *--p = 0;
    k->ksp = (uint64_t)p;
    return c;
}

/* charge un ELF64 statique et ses arguments dans un nouvel espace */
static struct espace *charge(const uint8_t *img, size_t taille, const char *args, int argc, size_t lg,
                             uint64_t *entree, uint64_t *sommet)
{
    struct { uint8_t ident[16]; uint16_t type, machine; uint32_t version; uint64_t entry, phoff, shoff;
             uint32_t flags; uint16_t ehsize, phentsize, phnum, a, b, c; } h;
    struct { uint32_t type, flags; uint64_t off, vaddr, paddr, filesz, memsz, align; } s;
    if (taille < sizeof h) return NULL;
    memcpy(&h, img, sizeof h);
    if (memcmp(h.ident, "\177ELF\2\1", 6) || h.machine != 62 || h.phoff > taille
        || h.phnum > (taille - h.phoff) / sizeof s) return NULL;
    struct espace *e = esp_cree();
    if (!e) return NULL;
    uint64_t fin = UBASE;
    for (int i = 0; i < h.phnum; i++) {
        memcpy(&s, img + h.phoff + i * sizeof s, sizeof s);
        if (s.type != 1 || !s.memsz) continue;
        if (s.vaddr < UBASE || s.vaddr >= UBASE + (1u << 28) || s.memsz > (1u << 24) || s.filesz > s.memsz
            || s.off > taille || s.filesz > taille - s.off) goto rate;
        for (uint64_t va = s.vaddr & ~0xfffull; va < s.vaddr + s.memsz; va += PAGE) {
            uint8_t *pg = esp_mappe(e, va, s.flags & 2);
            if (!pg) goto rate;
            uint64_t d = va > s.vaddr ? va : s.vaddr, f = s.vaddr + s.filesz;
            if (f > va + PAGE) f = va + PAGE;
            if (d < f) memcpy(pg + (d - va), img + s.off + (d - s.vaddr), f - d);
        }
        if (s.vaddr + s.memsz > fin) fin = s.vaddr + s.memsz;
    }
    e->tas0 = e->tas = (fin + PAGE - 1) & ~(uint64_t)(PAGE - 1);

    /* sommet de pile : tableau argv puis chaines, sur une seule page */
    size_t tab = (size_t)(argc + 1) * 8, total = (tab + lg + 15) & ~15ull;
    if (total > PAGE) goto rate;
    uint8_t *pg = esp_mappe(e, UFIN - PAGE, 1);
    if (!pg) goto rate;
    uint64_t base = UFIN - total, *argv = (uint64_t *)(pg + PAGE - total), chaine = base + tab;
    memcpy(pg + PAGE - total + tab, args, lg);
    for (int i = 0; i < argc; i++) {
        argv[i] = chaine;
        size_t n = strlen(args) + 1;
        chaine += n; args += n;
    }
    argv[argc] = 0;
    *entree = h.entry; *sommet = base;
    return e;
rate:
    esp_detruit(e);
    return NULL;
}

int proc_exec(struct cadre_trap *c, const char *nom, char *args, int argc, size_t lg)
{
    size_t taille;
    uint8_t *img = fs_charge(nom, &taille);
    uint64_t entree, sommet;
    struct espace *e = img ? charge(img, taille, args, argc, lg, &entree, &sommet) : NULL;
    free(img);
    if (!e) return -1;
    struct espace *ancien = courant->esp;
    courant->esp = e;
    esp_active(e);
    esp_detruit(ancien);
    const char *base = strrchr(nom, '/');
    strlcpy(courant->nom, base ? base + 1 : nom, sizeof courant->nom);
    pr_exec(&table, pid_courant);
    memset(c, 0, sizeof *c);
    c->rip = entree; c->rsp = sommet; c->cs = 0x23; c->ss = 0x1B; c->rflags = 0x202;
    c->rdi = (uint64_t)argc; c->rsi = sommet;
    return argc;                                 /* rax : le resultat remplace rax */
}

static int installe(int pid, struct espace *e, const char *nom)
{
    struct kproc *k = &procs[pid];
    k->pile = malloc(PILE_NOYAU);
    if (!k->pile) return -1;
    k->esp = e;
    k->sig_pere = 0;
    strlcpy(k->nom, nom, sizeof k->nom);
    return 0;
}
static void active(int pid)
{
    struct kproc *k = &procs[pid];
    k->ordo = ordo_cree(&ordo, 0);               /* NPROC > PMAX : il reste toujours une case */
    pid_de[k->ordo] = pid;
    k->vivant = 1;
}

int proc_premier(const char *nom, const char *arg)
{
    size_t taille;
    char args[64];
    ksnprintf(args, sizeof args, "/bin/%s", nom);
    uint8_t *img = fs_charge(args, &taille);
    size_t l = strlen(args) + 1, l2 = strlen(arg) + 1;
    memcpy(args + l, arg, l2);
    uint64_t entree, sommet;
    int argc = *arg ? 2 : 1;
    struct espace *e = img ? charge(img, taille, args, argc, argc == 2 ? l + l2 : l, &entree, &sommet) : NULL;
    free(img);
    if (!e || installe(1, e, nom)) return -1;
    strcpy(procs[1].cwd, "/");
    memset(&procs[1].fd, 0, sizeof procs[1].fd);
    for (int i = 0; i < 3; i++) fs_ouvre(&procs[1].fd, "/dev/tty", O_LECT | O_ECR);
    struct cadre_trap *c = prepare_pile(&procs[1]);
    memset(c, 0, sizeof *c);
    c->rip = entree; c->rsp = sommet; c->cs = 0x23; c->ss = 0x1B; c->rflags = 0x202;
    c->rdi = (uint64_t)argc; c->rsi = sommet;
    active(1);
    return 0;
}

int proc_fork(struct cadre_trap *c)
{
    int pid = pr_fork(&table, pid_courant);
    if (pid < 0) return -1;
    struct espace *e = esp_clone(courant->esp);
    if (!e || installe(pid, e, courant->nom)) {
        esp_detruit(e);
        table.p[pid].etat = E_LIBRE;
        return -1;
    }
    struct cadre_trap *f = prepare_pile(&procs[pid]);
    *f = *c;
    f->rax = 0;
    strcpy(procs[pid].cwd, courant->cwd);
    fd_copie(&courant->fd, &procs[pid].fd);
    active(pid);
    ordo.p[procs[pid].ordo].nice = ordo.p[courant->ordo].nice;
    return pid;
}

/* rend les ressources des processus que processus.c vient de declarer morts */
static void ramasse(void)
{
    for (int i = 2; i < PMAX; i++) {
        struct kproc *k = &procs[i];
        if (!k->vivant || table.p[i].etat != E_ZOMBIE) continue;
        k->vivant = 0;
        compat_mort(i);
        fd_ferme_tout(&k->fd);
        esp_detruit(k->esp);
        k->esp = NULL;
        ordo_retire(&ordo, k->ordo);
        reveiller(&procs[table.p[i].parent]);
        reveiller(&procs[1]);                    /* orphelins adoptes */
        for (int j = 2; j < PMAX; j++)           /* prctl : ses fils qui l'ont demande sont prevenus */
            if (procs[j].vivant && procs[j].sig_pere && procs[j].pere == i) {
                int s = procs[j].sig_pere;
                procs[j].sig_pere = 0;
                pr_kill(&table, j, s);
                i = 1;                           /* il peut en etre mort : on repasse */
            }
    }
}
void proc_masque(unsigned m)
{
    table.p[pid_courant].masque = m & ~(SIG(SKILL) | SIG(SSTOP));
    pr_livre(&table, pid_courant);               /* debloques : action par defaut */
    ramasse();
    if (table.p[pid_courant].etat == E_ZOMBIE) commuter();
}

_Noreturn void proc_quitte(int code)
{
    if (pid_courant == 1) { fs_sync(); kprintf("init termine (code %d)\n", code); eteindre(code); }
    pr_exit(&table, pid_courant, code);
    ramasse();
    commuter();                                  /* la pile sera rendue par le wait du pere */
    panique("un mort a repris la main");
}

int proc_attend(int *code)
{
    for (;;) {
        int r = pr_wait(&table, pid_courant, code);
        if (r > 0) { free(procs[r].pile); procs[r].pile = NULL; }
        if (r) return r;
        dormir(&procs[pid_courant]);
    }
}

int proc_tue(int pid, int sig)
{
    int r = pr_kill(&table, pid, sig);
    if (sig == SCONT) reveiller(&table);
    ramasse();
    if (table.p[pid_courant].etat == E_ZOMBIE) commuter();   /* on s'est tue soi-meme */
    return r;
}

void proc_retour_utilisateur(void)
{
    while (table.p[pid_courant].etat == E_ARRETE) dormir(&table);
    commuter();
}
