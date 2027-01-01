/* Interface noyau <-> programmes : types, constantes et structures partagees.
   Numeros d'appels et de signaux : ceux de Linux x86_64. */
#ifndef ABI_H
#define ABI_H

typedef unsigned char u8;  typedef unsigned short u16; typedef unsigned int u32; typedef unsigned long u64;
typedef int i32; typedef long i64;
typedef long ssize_t; typedef unsigned long size_t; typedef long off_t; typedef long time_t; typedef long clock_t;
typedef int pid_t; typedef unsigned int uid_t, gid_t, mode_t; typedef unsigned long ino_t, sigset_t;

enum {
    SYS_read=0, SYS_write=1, SYS_open=2, SYS_close=3, SYS_poll=7, SYS_stat=4, SYS_fstat=5, SYS_lseek=8, SYS_pread=17, SYS_pwrite=18, SYS_brk=12,
    SYS_sigaction=13, SYS_sigprocmask=14, SYS_sigreturn=15, SYS_ioctl=16, SYS_access=21, SYS_pipe=22,
    SYS_dup=32, SYS_dup2=33, SYS_pause=34, SYS_nanosleep=35, SYS_getitimer=36, SYS_setitimer=38, SYS_alarm=37, SYS_getpid=39, SYS_fork=57,
    SYS_execve=59, SYS_exit=60, SYS_wait4=61, SYS_kill=62, SYS_uname=63, SYS_fcntl=72, SYS_ftruncate=77,
    SYS_getcwd=79, SYS_chdir=80, SYS_rename=82, SYS_mkdir=83, SYS_rmdir=84, SYS_link=86, SYS_unlink=87,
    SYS_chmod=90, SYS_fchmod=91, SYS_chown=92, SYS_umask=95, SYS_gettimeofday=96, SYS_times=100, SYS_getuid=102,
    SYS_getgid=104, SYS_setuid=105, SYS_setgid=106, SYS_geteuid=107, SYS_getegid=108, SYS_setpgid=109,
    SYS_getppid=110, SYS_getpgrp=111, SYS_setsid=112, SYS_getpgid=121, SYS_getsid=124,
    SYS_sigpending=127, SYS_sigsuspend=130, SYS_utime=132, SYS_chroot=161, SYS_reboot=169, SYS_mknod=133, SYS_ptrace=101, SYS_acct=163, SYS_mount=165, SYS_umount=166, SYS_sync=162, SYS_getgroups=115, SYS_setgroups=116, SYS_getdents=217,
    SYS_select=23, SYS_sched_yield=24, SYS_sigtimedwait=128, SYS_sigqueue=129, SYS_sigaltstack=131,
    SYS_sched_setparam=142, SYS_sched_getparam=143, SYS_sched_setscheduler=144, SYS_sched_getscheduler=145,
    SYS_sched_get_priority_max=146, SYS_sched_get_priority_min=147, SYS_sched_rr_get_interval=148,
    SYS_timer_create=222, SYS_timer_settime=223, SYS_timer_gettime=224, SYS_timer_getoverrun=225, SYS_timer_delete=226,
    SYS_clock_settime=227, SYS_clock_gettime=228, SYS_clock_getres=229,
    SYS_mmap=9, SYS_mprotect=10, SYS_munmap=11, SYS_msync=26, SYS_mlock=149, SYS_gettid=186, SYS_tkill=200, SYS_futex=202,
    SYS_meminfo=500, SYS_arret=501, SYS_fil_cree=502, SYS_fil_fin=503, SYS_fil_tls=504, SYS_fil_sched=505, SYS_fil_temps=506, SYS_setreuid_effectif=507, SYS_procliste=508, SYS_trace=510, SYS_etat=511, SYS_prof=512, SYS_msgbuf=513, SYS_sysctl=514, SYS_host_info=515, SYS_kqueue=516, SYS_kevent=517, SYS_mach_port=518, SYS_mach_msg=519, SYS_gsync=520, SYS_pc_sample=521, SYS_getlogin=522, SYS_setlogin=523,
    SYS_mach_clock=580, SYS_semaphore=581, SYS_mach_task=582, SYS_mib=583, SYS_mach_objet=584, SYS_zone_info=585,
    /* sys/bsd : ktrace, procctl, rfork, _umtx_op, close_range, issetugid, kinfo */
    SYS_ktrace=600, SYS_utrace=601, SYS_procctl=602, SYS_rfork=603, SYS_umtx_op=604, SYS_close_range=605, SYS_issetugid=606, SYS_kinfo=607, SYS_kenv=608, SYS_uuidgen=609,
    /* sys/gnu/linux : a partir de 630 */
    SYS_eventfd=630, SYS_timerfd_create, SYS_timerfd_settime, SYS_timerfd_gettime, SYS_signalfd,
    SYS_inotify_init, SYS_inotify_add_watch, SYS_inotify_rm_watch, SYS_epoll_create, SYS_epoll_ctl, SYS_epoll_wait,
    SYS_memfd_create, SYS_mincore, SYS_mremap, SYS_madvise, SYS_flock, SYS_copy_file_range,
    SYS_prctl, SYS_sendmmsg, SYS_recvmmsg, SYS_sysinfo, SYS_setxattr, SYS_getxattr, SYS_listxattr, SYS_removexattr,
    SYS_pidfd_open, SYS_pidfd_send_signal, SYS_splice, SYS_getaffinity, SYS_setaffinity, SYS_getcpu,
    SYS_fichiers=509, SYS_getrlimit=97, SYS_statvfs=137, SYS_getpriority=140, SYS_setpriority=141, SYS_setrlimit=160,
    SYS_lstat=6, SYS_symlink=88, SYS_readlink=89, SYS_lchown=94,
    SYS_fchdir=81, SYS_openat=257, SYS_mkdirat=258, SYS_mknodat=259, SYS_fchownat=260, SYS_fstatat=262, SYS_unlinkat=263,
    SYS_renameat=264, SYS_linkat=265, SYS_symlinkat=266, SYS_readlinkat=267, SYS_fchmodat=268, SYS_faccessat=269,
    SYS_set_robust_list=273, SYS_utimensat=280,
    SYS_shmget=29, SYS_shmat=30, SYS_shmctl=31, SYS_semget=64, SYS_semop=65, SYS_semctl=66, SYS_shmdt=67, SYS_msgget=68,
    SYS_msgsnd=69, SYS_msgrcv=70, SYS_msgctl=71, SYS_fchown=93, SYS_setreuid=113, SYS_setregid=114, SYS_setresuid=117,
    SYS_getresuid=118, SYS_setresgid=119, SYS_getresgid=120, SYS_waitid=247, SYS_ppoll=271, SYS_getrandom=318, SYS_execveat=322
};

/* erreurs */
enum {
    EPERM=1, ENOENT, ESRCH, EINTR, EIO, ENXIO, E2BIG, ENOEXEC, EBADF, ECHILD, EAGAIN, ENOMEM, EACCES, EFAULT,
    EBUSY=16, EEXIST, EXDEV, ENODEV, ENOTDIR, EISDIR, EINVAL, ENFILE, EMFILE, ENOTTY, EFBIG=27, ENOSPC, ESPIPE,
    EROFS, EMLINK, EPIPE, EDOM, ERANGE, EDEADLK=35, ENAMETOOLONG=36, ENOLCK=37, ENOSYS=38, ENOTEMPTY=39, ELOOP=40,
    ENOMSG=42, EIDRM=43, EBADMSG=74, EOVERFLOW=75, EILSEQ=84, EMSGSIZE=90, ENODATA=61, ENOTSUP=95, ETIMEDOUT=110, EPROTO=71, ENOTSOCK=88, EDESTADDRREQ=89, EPROTOTYPE=91, ENOPROTOOPT=92, EPROTONOSUPPORT=93,
    EAFNOSUPPORT=97, EADDRINUSE=98, EADDRNOTAVAIL=99, ENETDOWN=100, ENETUNREACH=101, ENETRESET=102, ECONNABORTED=103, ECONNRESET=104,
    ENOBUFS=105, EISCONN=106, ENOTCONN=107, ECONNREFUSED=111, EHOSTUNREACH=113, EALREADY=114, EOWNERDEAD=130, ENOTRECOVERABLE=131, EINPROGRESS=115, ECANCELED=125
};
#define EOPNOTSUPP ENOTSUP
#define EWOULDBLOCK EAGAIN

#define NAME_MAX 59
#define LOGIN_NAME_MAX 32           /* nom de connexion, zero final compris */
#define PATH_MAX 256
#define OPEN_MAX 32
#define PIPE_BUF 4096
#define ARG_MAX 16384

/* open / fcntl */
#define O_RDONLY 0
#define O_WRONLY 1
#define O_RDWR 2
#define O_ACCMODE 3
#define O_CREAT 0100
#define O_EXCL 0200
#define O_NOCTTY 0400
#define O_TRUNC 01000
#define O_APPEND 02000
#define O_NONBLOCK 04000
#define O_DIRECTORY 0200000
#define O_NOFOLLOW 0400000
#define O_CLOEXEC 02000000
#define O_SYNC 04010000
#define O_DSYNC 010000
#define F_DUPFD 0
#define F_GETFD 1
#define F_SETFD 2
#define F_GETFL 3
#define F_SETFL 4
#define F_GETLK 5
#define F_SETLK 6
#define F_SETLKW 7
#define F_RDLCK 0
#define F_WRLCK 1
#define F_UNLCK 2
struct flock { short l_type, l_whence; off_t l_start, l_len; pid_t l_pid; };
#define NGROUPS_MAX 16
#define FD_CLOEXEC 1
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2
#define R_OK 4
#define W_OK 2
#define X_OK 1
#define F_OK 0

/* modes */
#define S_IFMT 0170000
#define S_IFIFO 0010000
#define S_IFSOCK 0140000
#define S_ISSOCK(m) (((m)&S_IFMT)==S_IFSOCK)
#define S_IFCHR 0020000
#define S_IFDIR 0040000
#define S_IFREG 0100000
#define S_IFLNK 0120000
#define S_ISUID 04000
#define S_ISGID 02000
#define S_ISVTX 01000
#define S_IRUSR 0400
#define S_IWUSR 0200
#define S_IXUSR 0100
#define S_IRGRP 040
#define S_IWGRP 020
#define S_IXGRP 010
#define S_IROTH 04
#define S_IWOTH 02
#define S_IXOTH 01
#define S_ISDIR(m) (((m)&S_IFMT)==S_IFDIR)
#define S_ISREG(m) (((m)&S_IFMT)==S_IFREG)
#define S_ISLNK(m) (((m)&S_IFMT)==S_IFLNK)
#define SYMLOOP_MAX 8
#define S_ISCHR(m) (((m)&S_IFMT)==S_IFCHR)
#define S_IFBLK 0060000
#define S_ISBLK(m) (((m)&S_IFMT)==S_IFBLK)
#define S_ISFIFO(m) (((m)&S_IFMT)==S_IFIFO)

struct stat {
    u64 st_dev; ino_t st_ino; mode_t st_mode; u32 st_nlink; uid_t st_uid; gid_t st_gid; u64 st_rdev;
    off_t st_size; time_t st_atime, st_mtime, st_ctime;
};
struct dirent { ino_t d_ino; char d_name[NAME_MAX + 1]; };
struct utsname { char sysname[32], nodename[32], release[32], version[32], machine[32]; };
struct utimbuf { time_t actime, modtime; };
#define AT_FDCWD (-100)
#define AT_SYMLINK_NOFOLLOW 0x100
#define AT_REMOVEDIR 0x200
#define AT_EACCESS 0x200
#define AT_SYMLINK_FOLLOW 0x400
#define AT_EMPTY_PATH 0x1000
#define UTIME_NOW ((1L << 30) - 1)
#define UTIME_OMIT ((1L << 30) - 2)
/* maillon de la liste des mutex robustes d'un fil, parcourue par le noyau quand le fil disparait */
struct maillon_robuste { unsigned long suiv; int ecart;   /* du mot de verrou au maillon */ int mort; };
struct timeval { time_t tv_sec; long tv_usec; };
struct timespec { time_t tv_sec; long tv_nsec; };
struct tms { clock_t tms_utime, tms_stime, tms_cutime, tms_cstime; };
#define CLK_TCK 100

/* attente */
#define WNOHANG 1
#define WUNTRACED 2
#define WSTOPPED 2
#define WEXITED 4
#define WCONTINUED 8
#define WNOWAIT 0x01000000
typedef enum { P_ALL, P_PID, P_PGID } idtype_t;
#define WIFCONTINUED(s) ((s) == 0xffff)
#define WIFEXITED(s) (((s) & 0x7f) == 0)
#define WEXITSTATUS(s) (((s) >> 8) & 0xff)
#define WIFSTOPPED(s) (((s) & 0xff) == 0x7f)
#define WSTOPSIG(s) WEXITSTATUS(s)
#define WIFSIGNALED(s) (((s) & 0x7f) != 0 && ((s) & 0x7f) != 0x7f)
#define WTERMSIG(s) ((s) & 0x7f)

/* signaux */
enum { SIGHUP=1, SIGINT, SIGQUIT, SIGILL, SIGTRAP, SIGABRT, SIGBUS, SIGFPE, SIGKILL, SIGUSR1, SIGSEGV,
       SIGUSR2, SIGPIPE, SIGALRM, SIGTERM, SIGCHLD=17, SIGCONT, SIGSTOP, SIGTSTP, SIGTTIN, SIGTTOU,
       SIGURG, SIGXCPU, SIGXFSZ, SIGVTALRM, SIGPROF, SIGWINCH, SIGPOLL, SIGPWR, SIGSYS };
#define NSIG 65
#define SIGRTMIN 34
#define SIGRTMAX 64
typedef void (*sighandler_t)(int);
#define SIG_DFL ((sighandler_t)0)
#define SIG_IGN ((sighandler_t)1)
#define SIG_ERR ((sighandler_t)-1)
#define SIG_BLOCK 0
#define SIG_UNBLOCK 1
#define SIG_SETMASK 2
#define SA_NOCLDSTOP 1
#define SA_NOCLDWAIT 2
#define SA_RESTORER 0x04000000
#define SA_RESTART 0x10000000
#define SA_SIGINFO 4
#define SA_ONSTACK 0x08000000
#define SA_NODEFER 0x40000000
#define SA_RESETHAND 0x80000000
union sigval { int sival_int; void *sival_ptr; };
typedef struct { int si_signo, si_errno, si_code; pid_t si_pid; uid_t si_uid; int si_status; void *si_addr; long si_band; union sigval si_value; } siginfo_t;
#define SI_USER 0
#define SI_QUEUE (-1)
#define SI_TIMER (-2)
#define SI_MESGQ (-3)
#define SI_ASYNCIO (-4)
#define SI_TKILL (-6)
#define CLD_EXITED 1
#define CLD_KILLED 2
#define CLD_DUMPED 3
#define CLD_TRAPPED 4
#define CLD_STOPPED 5
#define CLD_CONTINUED 6
typedef struct { void *ss_sp; int ss_flags; size_t ss_size; } stack_t;
#define SS_ONSTACK 1
#define SS_DISABLE 2
#define MINSIGSTKSZ 2048
#define SIGSTKSZ 8192
struct sigevent { int sigev_notify, sigev_signo; union sigval sigev_value; void (*sigev_notify_function)(union sigval); void *sigev_notify_attributes; };
#define SIGEV_SIGNAL 0
#define SIGEV_NONE 1
#define SIGEV_THREAD 2
struct itimerspec { struct timespec it_interval, it_value; };
#define TIMER_ABSTIME 1
#define TIMER_MAX 8
#define SIGQUEUE_MAX 32
struct sched_param { int sched_priority; };
#define SCHED_OTHER 0
#define SCHED_FIFO 1
#define SCHED_RR 2
/* select et pselect passent par un seul argument */
struct sel { int nfds; unsigned long *lit, *ecrit, *except; const struct timespec *delai; const sigset_t *masque; };
struct sigaction { union { sighandler_t sa_handler; void (*sa_sigaction)(int, siginfo_t *, void *); }; u64 sa_flags; void (*sa_restorer)(void); sigset_t sa_mask; };

/* memoire */
#define PROT_NONE 0
#define PROT_READ 1
#define PROT_WRITE 2
#define PROT_EXEC 4
#define MAP_SHARED 1
#define MAP_PRIVATE 2
#define MAP_FIXED 0x10
#define MAP_ANONYMOUS 0x20
#define MS_ASYNC 1
#define MS_INVALIDATE 2
#define MS_SYNC 4
/* mmap a six arguments : ils passent par une structure */
struct mmap_args { u64 adresse, longueur; int prot, drapeaux, fd; off_t decalage; };
/* poll */
#define POLLIN 0x001
#define POLLPRI 0x002
#define POLLOUT 0x004
#define POLLERR 0x008
#define POLLHUP 0x010
#define POLLNVAL 0x020
#define POLLRDNORM 0x040
#define POLLRDBAND 0x080
#define POLLWRNORM 0x100
#define POLLWRBAND 0x200
struct pollfd { int fd; short events, revents; };
typedef unsigned long nfds_t;
/* futex : attendre tant que *mot == valeur, ou reveiller au plus valeur attentes */
#define FUTEX_WAIT 0
#define FUTEX_WAKE 1
/* ajoute a FUTEX_WAIT sans delai : l'attente reprend apres un gestionnaire installe avec SA_RESTART */
#define FUTEX_RELANCE 128
struct fil_args { void (*entree)(void *); void *arg; void *pile; void *tls; };

/* reboot : les deux nombres de garde et les demandes */
#define REBOOT_MAGIE 0xfee1deadUL
#define REBOOT_MAGIE2 672274793UL
#define REBOOT_RELANCE 0x01234567UL
#define REBOOT_ARRET 0xcdef0123UL
#define REBOOT_ETEINT 0x4321fedcUL

/* terminal */
#define TCGETS 0x5401
#define TCSETS 0x5402
#define TIOCGPGRP 0x540F
#define TIOCSPGRP 0x5410
#define TIOCGWINSZ 0x5413
#define TIOCSWINSZ 0x5414
struct winsize { u16 ws_row, ws_col, ws_xpixel, ws_ypixel; };
#define TCSETSW 0x5403
#define TCSETSF 0x5404
#define TCSBRK 0x5409
#define TCXONC 0x540A
#define TCFLSH 0x540B
#define TIOCGPTN 0x80045430
#define TIOCSPTLCK 0x40045431
struct termios { u32 c_iflag, c_oflag, c_cflag, c_lflag; u8 c_cc[20]; u32 c_ispeed, c_ospeed; };
#define ICRNL 0400
#define BRKINT 02
#define IGNBRK 01
#define IGNPAR 04
#define PARMRK 010
#define INPCK 020
#define ISTRIP 040
#define INLCR 0100
#define IGNCR 0200
#define IXON 02000
#define IXOFF 010000
#define CSIZE 060
#define CS5 0
#define CS6 020
#define CS7 040
#define CS8 060
#define CSTOPB 0100
#define CREAD 0200
#define PARENB 0400
#define PARODD 01000
#define HUPCL 02000
#define CLOCAL 04000
#define ECHOK 040
#define ECHONL 0100
#define NOFLSH 0200
#define IEXTEN 0100000
#define OPOST 1
#define ONLCR 4
#define OCRNL 010
#define ONLRET 040
#define ISIG 1
#define ICANON 2
#define ECHO 8
#define ECHOE 020
#define TOSTOP 0400
enum { VINTR=0, VQUIT, VERASE, VKILL, VEOF, VTIME, VMIN, VSTART=8, VSTOP, VSUSP, VEOL };
#define NCCS 20
#define _POSIX_VDISABLE 0
#define TCSANOW 0
#define TCSADRAIN 1
#define TCSAFLUSH 2
#define TCIFLUSH 0
#define TCOFLUSH 1
#define TCIOFLUSH 2
#define TCOOFF 0
#define TCOON 1
#define TCIOFF 2
#define TCION 3

/* noms et valeurs des priorites et des limites, partages avec sys/resource.h et sys/statvfs.h */
#define PRIO_PROCESS 0
#define PRIO_PGRP 1
#define PRIO_USER 2
#define NZERO 20
struct noyau_limite { u64 cur, max; };
struct statvfs { unsigned long f_bsize, f_frsize; u64 f_blocks, f_bfree, f_bavail, f_files, f_ffree, f_favail; unsigned long f_fsid, f_flag, f_namemax; };
#define ST_RDONLY 1
#define ST_NOSUID 2
/* fichiers tenus par les processus, pour fuser : genre 'f' descripteur, 'c' repertoire courant, 'm' projection */
struct fichinfo { int pid; u32 uid, dev; u64 ino; int genre; };
struct procinfo { int pid, ppid, pgid, sid; u32 uid; int zombie; u64 temps; char nom[32]; u32 gid, euid; int nice; u64 age; int tty; u64 vsz; };
struct sysctl_val { char nom[32]; char val[64]; int modifiable, nombre; };    /* nombre : val est un entier */
struct meminfo { u64 pages_libres, pages_totales, procs, inodes, fichiers; };
/* ---------- IPC System V ---------- */
typedef int key_t;
typedef unsigned long msgqnum_t, msglen_t, shmatt_t;
#define IPC_PRIVATE ((key_t)0)
#define IPC_CREAT 01000
#define IPC_EXCL 02000
#define IPC_NOWAIT 04000
#define IPC_RMID 0
#define IPC_SET 1
#define IPC_STAT 2
/* propre a ce systeme, pour ipcs : l'objet de la place donnee ; rend son identifiant */
#define IPC_STAT_INDEX 100
/* dans le mode rendu par IPC_STAT_INDEX : un envoi ou une reception attend sur la file */
#define IPC_ATTEND_ENVOI 01000
#define IPC_ATTEND_RECEPTION 02000
struct ipc_perm { uid_t uid; gid_t gid; uid_t cuid; gid_t cgid; mode_t mode; key_t __key; unsigned __seq; };
struct msqid_ds { struct ipc_perm msg_perm; msgqnum_t msg_qnum; msglen_t msg_qbytes, msg_cbytes; pid_t msg_lspid, msg_lrpid; time_t msg_stime, msg_rtime, msg_ctime; };
#define MSG_NOERROR 010000
#define MSGMAX 4096UL
#define MSGMNB 16384UL
struct semid_ds { struct ipc_perm sem_perm; unsigned long sem_nsems; time_t sem_otime, sem_ctime; };
struct sembuf { unsigned short sem_num; short sem_op, sem_flg; };
#define SEM_UNDO 010000
#define GETPID 11
#define GETVAL 12
#define GETALL 13
#define GETNCNT 14
#define GETZCNT 15
#define SETVAL 16
#define SETALL 17
#define SEMVMX 32767
#define SEMOPM 32
struct shmid_ds { struct ipc_perm shm_perm; size_t shm_segsz; pid_t shm_lpid, shm_cpid; shmatt_t shm_nattch; time_t shm_atime, shm_dtime, shm_ctime; };
#define SHM_RDONLY 010000
#define SHM_RND 020000
#define SHMMAX (512 * 4096UL)

/* ---------- prises (sockets) ---------- */
enum { SYS_truncate = 76, SYS_dup3 = 292, SYS_pipe2 = 293, SYS_socket = 41, SYS_connect, SYS_accept, SYS_sendto, SYS_recvfrom, SYS_sendmsg, SYS_recvmsg, SYS_shutdown,
       SYS_bind, SYS_listen, SYS_getsockname, SYS_getpeername, SYS_socketpair, SYS_setsockopt, SYS_getsockopt, SYS_accept4 = 288 };
typedef unsigned short sa_family_t;
typedef unsigned socklen_t;
struct sockaddr { sa_family_t sa_family; char sa_data[14]; };
struct sockaddr_un { sa_family_t sun_family; char sun_path[108]; };
typedef unsigned short in_port_t;
typedef unsigned in_addr_t;
struct in_addr { in_addr_t s_addr; };
struct sockaddr_in { sa_family_t sin_family; in_port_t sin_port; struct in_addr sin_addr; unsigned char sin_zero[8]; };
struct in6_addr { unsigned char s6_addr[16]; };
struct sockaddr_in6 { sa_family_t sin6_family; in_port_t sin6_port; unsigned sin6_flowinfo; struct in6_addr sin6_addr; unsigned sin6_scope_id; };
struct sockaddr_storage { sa_family_t ss_family; char __fin[126]; } __attribute__((aligned(8)));
#ifndef __IOVEC
#define __IOVEC
struct iovec { void *iov_base; unsigned long iov_len; };
#endif
struct msghdr { void *msg_name; socklen_t msg_namelen; struct iovec *msg_iov; unsigned long msg_iovlen; void *msg_control; unsigned long msg_controllen; int msg_flags; };
struct cmsghdr { unsigned long cmsg_len; int cmsg_level, cmsg_type; };
struct linger { int l_onoff, l_linger; };
#define AF_UNSPEC 0
#define AF_UNIX 1
#define AF_LOCAL 1
#define AF_INET 2
#define AF_INET6 10
#define PF_UNSPEC AF_UNSPEC
#define PF_UNIX AF_UNIX
#define PF_LOCAL AF_UNIX
#define PF_INET AF_INET
#define PF_INET6 AF_INET6
#define SOCK_STREAM 1
#define SOCK_DGRAM 2
#define SOCK_RAW 3
#define SOCK_SEQPACKET 5
#define SOCK_NONBLOCK 04000
#define SOCK_CLOEXEC 02000000
#define SOL_SOCKET 1
#define SCM_RIGHTS 1
#define SO_DEBUG 1
#define SO_REUSEADDR 2
#define SO_TYPE 3
#define SO_ERROR 4
#define SO_DONTROUTE 5
#define SO_BROADCAST 6
#define SO_SNDBUF 7
#define SO_RCVBUF 8
#define SO_KEEPALIVE 9
#define SO_OOBINLINE 10
#define SO_LINGER 13
#define SO_RCVLOWAT 18
#define SO_SNDLOWAT 19
#define SO_RCVTIMEO 20
#define SO_SNDTIMEO 21
#define SO_ACCEPTCONN 30
#define SO_PROTOCOL 38
#define SO_DOMAIN 39
#define MSG_OOB 1
#define MSG_PEEK 2
#define MSG_DONTROUTE 4
#define MSG_CTRUNC 8
#define MSG_TRUNC 0x20
#define MSG_DONTWAIT 0x40
#define MSG_EOR 0x80
#define MSG_WAITALL 0x100
#define MSG_NOSIGNAL 0x4000
#define MSG_CMSG_CLOEXEC 0x40000000
#define SHUT_RD 0
#define SHUT_WR 1
#define SHUT_RDWR 2
#define SOMAXCONN 16
#define IPPROTO_IP 0
#define IPPROTO_ICMP 1
#define IPPROTO_TCP 6
#define IPPROTO_UDP 17
#define IPPROTO_IPV6 41
#define IPV6_V6ONLY 26
#define IPPROTO_RAW 255
#define TCP_NODELAY 1
#endif
