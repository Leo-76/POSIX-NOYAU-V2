#ifndef K_H
#define K_H
#include "abi.h"
#include "gnu_linux.h"

#define NULL ((void *)0)
#define PAGE 4096UL
#define NPROC 64
#define NFIL 128
#define NREGION 128
#define MMAP_BAS  0x48000000UL
#define MMAP_HAUT 0x7f000000UL
#define NRAM 512             /* inodes en memoire */
#define NDISQUE_MAX 256       /* puis ceux du disque */
#define NRAM_SUP 1024         /* puis d'autres en memoire : le format du disque depend de NRAM */
#define NINODE (NRAM + NDISQUE_MAX + NRAM_SUP)
#define NFILE 256
#define KPILE 16384
#define TAILLE_MAX (64UL << 20)   /* plus gros fichier en memoire ; 2 Mo sur /disque */
#define HZ 100
#define USER_BASE 0x40000000UL
#define USER_TOP  0x80000000UL
#define USER_PILE_HAUT 0x7ffff000UL
#define USER_PILE_PAGES 32
#define ERESTART_NOHAND 513      /* relance seulement si aucun gestionnaire ne s'execute */
#define ERESTART 512            /* interne : appel a relancer apres un signal */
#define BIT(s) (1UL << ((s) - 1))

/* cadre sauvegarde a l'entree dans le noyau (voir trap.S) */
struct cadre {
    u64 r15, r14, r13, r12, r11, r10, r9, r8, rbp, rdi, rsi, rdx, rcx, rbx, rax;
    u64 vec, err, rip, cs, rflags, rsp, ss;
};

struct inode {
    u32 ino, mode, uid, gid, nlink, refs, rdev;
    u64 size; time_t atime, mtime, ctime;
    u64 *pages;                 /* 512 pages d'index de 512 adresses de pages */
    struct pipe *pipe;          /* FIFO ouverte */
    u8 utilise, disque;
};
struct pipe { char *buf; u32 lu, ecrit, lecteurs, ecrivains, ouv_l, ouv_e; u8 utilise; };
/* description de fichier ouvert : partagee par dup et fork (position commune) */
struct file { int refs, flags; struct gnufd *gl;   /* sys/kern (appels Linux) */ struct inode *ip; struct pipe *pipe; struct sock *sock; struct kqueue *kq; u64 off; int tty;               /* esclave de pseudo-terminal ouvert : place + 1 */ };

/* un processus : ce que ses fils d'execution partagent */
enum etat { LIBRE, VIVANT, ARRETE, ZOMBIE };
struct region { u64 debut, fin, off; struct inode *ip; u8 prot, max, partage, shm; };
struct proc {
    enum etat etat;
    int pid, ppid, pgid, sid, statut;
    u64 *pml4;
    struct file *fd[OPEN_MAX]; u32 cloexec;
    u32 groupes[NGROUPS_MAX]; int ngroupes;
    struct inode *cwd; struct inode *prac;   /* racine posee par chroot ; NULL : la vraie */
    struct inode *at_base[2]; const char *at_chemin[2]; int at_n;   /* appels *at */
    u32 umask, uid, euid, suid, gid, egid, sgid;
    char login[LOGIN_NAME_MAX];  /* nom de connexion de la session (setlogin) */
    u64 brk_debut, brk;
    struct region regions[NREGION];
    struct sigaction act[NSIG]; u64 pending;
    u64 alarme;                 /* echeance d'alarm et d'ITIMER_REAL en tics ; 0 = aucune */
    u64 alarme_periode;
    u64 it_reste[2], it_periode[2];  /* ITIMER_VIRTUAL et ITIMER_PROF, en tics du processeur */
    siginfo_t info[NSIG];       /* signaux ordinaires en attente */
    siginfo_t file[SIGQUEUE_MAX]; int nfile;    /* signaux temps reel, dans l'ordre */
    struct minuteur { u8 pris, absolu; int clock, notifie, signo, perdus; union sigval valeur; u64 fin, periode; } minuteurs[TIMER_MAX];
    int arret_signale, sig_arret, a_exec, continue_signale;
    u64 utime, stime, cutime, cstime;
    long decal_cpu;                             /* pose par clock_settime */
    char nom[32];               /* dernier programme execute, pour ps */
    int nice;                   /* -20 (favorise) a 19 */
    u64 debut;                  /* tic de sa creation, pour la comptabilite */
    u8 suivi; int suivi_sig;    /* ptrace : suivi par le pere ; signal a livrer a la reprise */
    struct inode *prof; u32 *prof_pages[16];    /* releve de profil */
    int pdeathsig;              /* prctl : signal a la mort du pere */
    u64 lim_fichier, lim_fichier_max;   /* RLIMIT_FSIZE, en octets */
    struct noyau_limite lim[7];  /* les autres limites, indices RLIMIT_* (la case 3 reste libre) */
    struct inode *trace;        /* fichier qui recoit la trace des appels, ou NULL */
    u8 sugid;                   /* identites changees depuis le dernier execve (issetugid) */
    u8 faucheur, sans_trace, sans_privilege;    /* procctl : adopte ses descendants ; pas de trace ; pas de set-uid */
    int sig_pere;               /* procctl : signal recu quand le pere disparait */
    struct inode *ktr;          /* fichier de ktrace, ou NULL */
    u32 ktr_points; u8 ktr_root;    /* points releves ; trace posee par root */
};
/* un fil d'execution : ce que l'ordonnanceur choisit */
enum etat_fil { F_LIBRE, F_PRET, F_DORT };
struct fil {
    enum etat_fil etat;
    int tid; struct proc *p;
    u64 ksp; u8 *kpile; struct cadre *tf;
    void *canal; int interrompu;
    u64 reveil;                 /* en tics ; 0 = aucun */
    u64 sommeil;                /* echeance d'un nanosleep a reprendre */
    u64 pending, bloques, masque_sauve; int a_masque_sauve;
    u64 attendu;                /* signaux attendus par sigtimedwait */
    stack_t pile_sig;
    int politique, prio;
    u64 fsbase, temps;
    long decal_temps;
    int passe, tranche;         /* pour nice : tours sautes, tics consommes */
    u8 fpu[512] __attribute__((aligned(16)));   /* registres x87 et SSE (format FXSAVE) */
    struct file *tenu;          /* fichier en cours d'utilisation pendant un appel bloquant */
    int sem, sem_num, sem_zero; /* semop en attente : ensemble + 1, semaphore, attente de zero */
    u64 robuste;                /* adresse utilisateur de la tete de la liste des mutex robustes */
};

extern struct proc procs[NPROC], *cur;    /* processus courant */
extern struct fil fils[NFIL], *moi;       /* fil courant */
extern u64 tics, heure_frac; extern time_t heure_boot;   /* temps reel = heure_boot*HZ + heure_frac + tics */
void temps_horloge_change(long);

/* lib.c */
void *memcpy(void *, const void *, u64); void *memset(void *, int, u64); void *memmove(void *, const void *, u64);
int memcmp(const void *, const void *, u64);
u64 strlen(const char *); int strcmp(const char *, const char *); void strlcpy(char *, const char *, u64);
void kprintf(const char *, ...); void panique(const char *) __attribute__((noreturn));
static inline void outb(u16 p, u8 v) { __asm__ volatile("outb %0,%1" :: "a"(v), "Nd"(p)); }
static inline u8 inb(u16 p) { u8 v; __asm__ volatile("inb %1,%0" : "=a"(v) : "Nd"(p)); return v; }
static inline void outw(u16 p, u16 v) { __asm__ volatile("outw %0,%1" :: "a"(v), "Nd"(p)); }

/* mm.c */
void mm_init(u64 debut, u64 fin), mm_ajoute(u64 debut, u64 fin);
void *page_alloc(void); void page_free(void *); u64 pages_libres(void), pages_totales(void);
void page_ref(void *);
int vm_pose(u64 *, u64 va, u64 phys, int prot, int partage); void vm_retire(u64 *, u64 va); void vm_droits(u64 *, u64 va, int prot);
u64 *vm_nouveau(void); void vm_detruit(u64 *); int vm_map(u64 *, u64 va, int ecriture);
int vm_copie(u64 *dst, u64 *src); void vm_active(u64 *); void vm_noyau(void);
u64 vm_phys(u64 *, u64 va, int ecriture);
/* vm/mm/echange.c */
void echange_init(u32 lba, u32 pages); void echange_etat(u64 *total, u64 *libres, u64 *parties, u64 *revenues);
int vm_echange_faute(u64 *, u64 va); void vm_epingle(u64 *, u64 va); u64 pages_disponibles(void);
int copyin(void *, u64 uva, u64 n); int copyout(u64 uva, const void *, u64 n);
int user_ok(u64 uva, u64 n, int ecriture); int copyinstr(char *, u64 uva, u64 max);

/* proc.c */
void proc_init(void); struct proc *proc_alloue(void); void ordonnanceur(void) __attribute__((noreturn));
int groupe_orphelin(int pgid, struct proc *mourant);
void sched(void); void yield(void); void preempte(void); int dormir(void *canal); void reveiller(void *canal);
int sys_fork(void); struct fil *fil_alloue(struct proc *); void fil_libere(struct fil *); void autres_fils_tues(void); int pid_nouveau(void); int reveiller_n(void *canal, int n);
/* mmap.c */
long sys_mmap(u64); long sys_munmap(u64, u64); long sys_mprotect(u64, u64, u64); long sys_msync(u64, u64, u64); long sys_mlock(u64, u64);
void regions_libere(struct proc *); void regions_copie(struct proc *, struct proc *); int faute_page(u64 va, int ecriture);
void mmap_protege(struct inode *);
/* fil.c */
long fil_appel(long n, u64 a, u64 b, u64 d); void msr_fs(u64); void proc_exit(int statut) __attribute__((noreturn)); long sys_wait4(int, u64, int);
void swtch(u64 *ancien, u64 nouveau);

/* menu.c, tty.c */
extern volatile u16 *ecran_texte; extern u64 pdpt_noyau[], ecran_pdpt_case, ecran_pdpt_valeur;
void ecran_init(u32, const u32 *), ecran_rafraichit(void), ecran_curseur(u16);
int menu_demarrage(void); void clavier_qwerty(void); time_t horloge_rtc(void);

/* temps.c ; bsd/kern/kern_time.c */
void temps_tic(struct proc *); long temps_appel(struct cadre *);
/* bsd/kern/sys_generic.c, fs/file.c, dev/tty.c */
long sys_select(u64), sys_poll(u64, u64, i64); struct file *fd_get(int); int tty_pret(u32 rdev, int ecriture);

/* signal.c */
int signal_info(struct proc *, int, const siginfo_t *); int signal_prend(struct fil *, int, siginfo_t *); void signal_purge(struct proc *, int); int signal_fil(struct fil *, int);
void signal_envoie(struct proc *, int); void signal_fils(struct proc *pere, struct proc *fils, int code, int statut); int signal_groupe(int pgid, int sig); int signal_en_attente(struct fil *);
void signaux_livre(struct cadre *, int appel); void sys_sigreturn(struct cadre *);
long sys_kill(int pid, int sig);

/* fs.c */
void fs_init(void); extern struct inode *racine;
struct inode *iget(struct inode *); void iput(struct inode *);
/* trace des appels (sys/kern/trace.c) */
struct trace_appel { u64 num, a, b, c; char chemin[96]; };
long sys_trace(int fd);
void trace_arrete(struct proc *);
void trace_prend(struct trace_appel *, const struct cadre *);
void trace_ecrit(const struct trace_appel *, long r);
int namei(const char *, struct inode **); int lnamei(const char *, struct inode **);
extern u8 fpu_neuf[512]; void fpu_init(void);
static inline void fpu_garde(u8 *p) { __asm__ volatile("fxsave64 (%0)" :: "r"(p) : "memory"); }
static inline void fpu_rend(const u8 *p) { __asm__ volatile("fxrstor64 (%0)" :: "r"(p) : "memory"); }
int fs_symlink(const char *contenu, const char *chemin); void robuste_libere(struct fil *); int fs_suit_final(const char *, char *res); int nameiparent(const char *, struct inode **, char *nom);
int dir_cherche(struct inode *, const char *, struct inode **);
int dir_ajoute(struct inode *, const char *, struct inode *); int dir_retire(struct inode *, const char *);
int dir_vide(struct inode *); int permission(struct inode *, int masque); int membre(u32 gid);
void droits_abaisse(struct inode *);
struct inode *ialloc(u32 mode, int disque); struct inode *inode_numero(u32);
long inode_lit(struct inode *, void *, u64 off, u64 n); long inode_ecrit(struct inode *, const void *, u64 off, u64 n);
void inode_tronque(struct inode *, u64);
u8 *inode_page(struct inode *, u64 n);     /* page n du contenu, creee au besoin */
int fs_cree(const char *, u32 mode, u32 rdev, struct inode **);
int fs_link(const char *, const char *); int fs_unlink(const char *); int fs_rmdir(const char *);
int fs_mkdir(const char *, u32); int fs_rename(const char *, const char *);
int fs_getcwd(struct inode *, char *, u64);
int fs_sous_racine(struct inode *);     /* le dossier est-il sous la racine du processus ? */
u32 fs_nb_inodes(void);
time_t maintenant(void);

/* ata.c, disque.c */
u32 ata_init(void); int ata_lit(u32 lba, void *, int n); int ata_ecrit(u32 lba, const void *, int n); void ata_vide_cache(void);
u32 sata_secteurs(void); int sata_lit(u32 lba, void *, int n); int sata_ecrit(u32 lba, const void *, int n); void sata_vide(void);
u32 bloc_init(void); int bloc_lit(u32 lba, void *, int n); int bloc_ecrit(u32 lba, const void *, int n); void bloc_vide_cache(void); int bloc_sur_sata(void); int bloc_sur_nvme(void); int bloc_sur_ide(void);
u32 nvme_secteurs(void); int nvme_lit(u32 lba, void *, int n); int nvme_ecrit(u32 lba, const void *, int n); void nvme_vide(void);
struct inode *disque_monte(void); void disque_sync(void); void disque_inode(struct inode *);
int disque_present(struct inode *, u64 page); int disque_lit(struct inode *, u64 page, void *); int disque_ecrit(struct inode *, u64 page, const void *);
void disque_tronque(struct inode *, u64);
void disque_etat(u64 *blocs, u64 *libres, u64 *inodes, u64 *inodes_libres);
void fs_monte_disque(void);
int fs_disque_monte(void); long fs_monte(void); long fs_demonte(void); void disque_demonte(void);

/* file.c */
long sys_open(const char *, int, u32); long sys_close(int); long sys_read(int, u64, u64); long sys_write(int, u64, u64);
long sys_lseek(int, long, int); long sys_dup(int); long sys_dup2(int, int); long sys_pipe(u64);
struct etat_machine;
long ptrace_appel(int req, int pid, u64 adr, u64 donnee); long prof_pose(u64 chemin);
void prof_tic(u64 rip); void prof_fin(void); void prof_libere(struct proc *); void prof_arrete(struct proc *);
u64 vm_debogue(u64 *pml4, u64 va, int ecriture);
long compta_pose(u64 chemin); void compta_note(int statut); void compta_etat(struct etat_machine *);
extern u64 tics_utilisateur, tics_noyau, tics_repos, secteurs_lus, secteurs_ecrits;
u32 nb_prises(unsigned long *max);
long sys_fcntl(int, int, long); struct pipe *pipe_alloue(void); void pipe_libere(struct pipe *);
long pipe_lit(struct file *, u64 buf, u64 n), pipe_ecrit(struct file *, u64 buf, u64 n); int lisible(struct file *), ecrivable(struct file *); void file_ferme(struct file *); u32 nb_fichiers(void);

/* sock.c */
struct file *file_alloue(void); void file_lache(struct file *); int fd_libre(int min);
long sock_appel(struct cadre *); long sock_ioctl(int, u64); void sock_ferme(struct sock *); int sock_poll(struct sock *);
long sock_lit(struct file *, u64 buf, u64 n); long sock_ecrit(struct file *, u64 buf, u64 n);
/* verrou.c */
long verrou_fcntl(struct file *, int cmd, u64 uarg);
void verrous_libere(struct inode *, int pid);

/* tty.c ; numeros de peripheriques des terminaux (2 : /dev/null, 3 : /dev/zero) */
#define RDEV_CONSOLE 1
#define RDEV_TTY 4                      /* /dev/tty : le terminal de controle */
#define RDEV_PTMX 5
#define RDEV_ESCLAVE 16                 /* /dev/pts/0 a 7 */
#define RDEV_MAITRE 32
struct tty; struct file;
void tty_init(void); void tty_recoit(u8); struct tty *tty_de(u32 rdev, int *maitre);
long tty_lit(u32 rdev, u64, u64, int nonblock); long tty_ecrit(u32 rdev, u64, u64, int nonblock);
long tty_ioctl(u32 rdev, int, u64); void console_putc(char);
extern int console_muette;
/* kern/host.c */
extern struct vm_compteurs { u64 defauts, lues, donnees, rendues, copies; } vm_compteurs;
long sys_host_info(u64, u64, u64);
long sys_zone_info(u64, u64), sys_kenv(int, u64, u64, u64), sys_uuidgen(u64, int);
int kenv_pose(const char *, const char *);
/* kern : ports et messages Mach */
long sys_mach_port(int, u32, u64), sys_mach_msg(u64); void ipc_port_fin(int pid);
/* kern (XNU) : horloges, semaphores, taches, regions ; noms de sysctl */
struct mach_objet; struct region_appel;
long sys_mach_clock(int, int, u64), sys_semaphore(u64), sys_mach_task(int, u32, u64), sys_mach_objet(u64, u64), sys_mib(u64, long);
void semaphore_fin(int pid); int semaphore_objet(int, struct mach_objet *);
int vm_region_suivante(struct proc *, struct region_appel *); void vm_tailles(struct proc *, unsigned long *, unsigned long *);
/* kern/gsync.c, pc_sample.c */
long sys_gsync(u64), sys_pc_sample(u64); void pc_releve(u64 rip), pc_releve_fin(int pid);
/* kern : appels Linux */
struct gnufd;
long linux_appel(struct cadre *);
long gl_lit(struct file *, u64 buf, u64 n), gl_ecrit(struct file *, u64 buf, u64 n);
int gl_etat(struct file *);                     /* POLLIN, POLLOUT */
void gl_fichier_fin(struct file *);             /* derniere fermeture */
void inotify_note(struct inode *, u32 masque, const char *nom);
void xattr_oublie(u32 ino);
int poll_etat(struct file *, int voulu);
/* kern/mach_factor.c */
struct host_load_info;
void compute_mach_factor(void), charge_lit(struct host_load_info *);
/* bsd/kern/kern_event.c */
long sys_kqueue(int), sys_kevent(int, u64); void kqueue_ferme(struct kqueue *); void knote_fdclose(int);
/* bsd/kern/kern_sysctl.c */
extern char nom_machine[64]; long sys_sysctl(u64, long, u64);
/* bsd/kern/subr_msgbuf.c */
void msgbuf_ajoute(char); long msgbuf_copie(u64, u64); void msgbuf_efface(void); void clavier_irq(void); void serie_irq(void);
int pty_ouvre_maitre(struct file *); int tty_ouvre(struct file *, int drapeaux); void tty_ferme(struct file *);
int tty_de_session(int sid); u64 vm_taille(struct proc *p); void limites_initiales(struct proc *p);
void tty_fin_session(int sid); void tty_minuteur(void);

/* entropie.c : alea de repli, sans RDRAND */
#define ENTROPIE_SERIE 1
#define ENTROPIE_CLAVIER 2
#define ENTROPIE_DISQUE 3
void entropie_evenement(int source, u8 donnee);
long entropie_lit(void *, u64);

/* exec.c */
long sys_execve(const char *, u64 argv, u64 envp);
long exec_noyau(const char *, char *const argv[], char *const envp[]);

/* syscall.c */
void syscall(struct cadre *);
long ipc_appel(struct cadre *);
void ipc_fin(int pid);
void shm_detache_tout(struct proc *);
long mmap_segment(struct inode *, u64 adr, int prot);
long mmap_detache(u64 adr, struct inode **);
long sys_waitid(int genre, int id, u64 uinfo, int options);
long sys_ppoll(u64 u, u64 nb, u64 udelai, u64 umasque);
long sys_fexecve(int fd, u64 argv, u64 envp);
/* bsd/kern/kern_fork.c, kern_descrip.c, kern_prot.c */
long sys_rfork(int drapeaux), sys_close_range(u64 bas, u64 haut, int drapeaux), sys_issetugid(void);
/* bsd/kern/kern_procctl.c */
long sys_procctl(int, int, u64); struct proc *faucheur_de(struct proc *);
/* bsd/kern/kern_proc.c */
long sys_kinfo(u64, u64, u64);
/* bsd/kern/kern_umtx.c */
long sys_umtx_op(u64);
/* bsd/kern/kern_ktrace.c */
long sys_ktrace(u64, u64, int), sys_utrace(u64, u64);
void ktrace_arrete(struct proc *), ktrace_herite(struct proc *), ktrace_appel(const struct trace_appel *, u64);
void ktrace_retour(u64 num, long r), ktrace_signal(int sig, int code, u64 action);
#endif
