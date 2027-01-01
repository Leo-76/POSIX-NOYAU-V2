/* l'aiguillage : chaque domaine a son fichier, range comme dans XNU et FreeBSD
   (sys/bsd/kern, sys/bsd/vfs) ; il ne reste ici que les appels d'une ligne */
long vfs_appel(struct cadre *), descrip_appel(struct cadre *), generic_appel(struct cadre *), pipe_appel(struct cadre *);
long sig_appel(struct cadre *), sched_appel(struct cadre *), exit_appel(struct cadre *), fork_appel(struct cadre *);
long exec_appel(struct cadre *), mman_appel(struct cadre *), prot_appel(struct cadre *), resource_appel(struct cadre *);
long xxx_appel(struct cadre *), info_appel(struct cadre *), random_appel(struct cadre *);

long appel(struct cadre *c)
{
    u64 a = c->rdi, b = c->rsi, d = c->rdx;
    if (c->rax >= SYS_eventfd) return linux_appel(c);
    switch (c->rax) {
    case SYS_openat: case SYS_mkdirat: case SYS_mknodat: case SYS_fchownat: case SYS_fstatat: case SYS_unlinkat:
    case SYS_renameat: case SYS_linkat: case SYS_symlinkat: case SYS_readlinkat: case SYS_fchmodat: case SYS_faccessat:
    case SYS_utimensat: case SYS_fchdir: case SYS_open: case SYS_stat: case SYS_lstat: case SYS_symlink:
    case SYS_readlink: case SYS_fstat: case SYS_lseek: case SYS_access: case SYS_truncate: case SYS_ftruncate:
    case SYS_getcwd: case SYS_chdir: case SYS_chroot: case SYS_rename: case SYS_link: case SYS_mkdir: case SYS_rmdir:
    case SYS_unlink: case SYS_mount: case SYS_umount: case SYS_mknod: case SYS_chmod: case SYS_fchmod: case SYS_chown:
    case SYS_lchown: case SYS_fchown: case SYS_utime: case SYS_umask: case SYS_getdents: case SYS_sync:
    case SYS_statvfs:
        return vfs_appel(c);
    case SYS_close: case SYS_dup: case SYS_dup2: case SYS_dup3: case SYS_fcntl: case SYS_close_range:
        return descrip_appel(c);
    case SYS_read: case SYS_write: case SYS_pread: case SYS_pwrite: case SYS_ioctl: case SYS_select: case SYS_poll:
    case SYS_ppoll:
        return generic_appel(c);
    case SYS_pipe: case SYS_pipe2:
        return pipe_appel(c);
    case SYS_sched_yield: case SYS_sched_get_priority_max: case SYS_sched_get_priority_min: case SYS_sched_getscheduler:
    case SYS_sched_getparam: case SYS_sched_setparam: case SYS_sched_setscheduler: case SYS_sched_rr_get_interval:
        return sched_appel(c);
    case SYS_sigaction: case SYS_sigprocmask: case SYS_sigpending: case SYS_sigsuspend: case SYS_pause: case SYS_kill:
    case SYS_sigaltstack: case SYS_sigtimedwait: case SYS_sigqueue:
        return sig_appel(c);
    case SYS_nanosleep: case SYS_getitimer: case SYS_setitimer: case SYS_alarm: case SYS_clock_gettime:
    case SYS_clock_getres: case SYS_clock_settime: case SYS_times: case SYS_gettimeofday: case SYS_timer_create:
    case SYS_timer_settime: case SYS_timer_gettime: case SYS_timer_getoverrun: case SYS_timer_delete:
        return temps_appel(c);
    case SYS_exit: case SYS_wait4: case SYS_waitid:
        return exit_appel(c);
    case SYS_fork: case SYS_rfork:
        return fork_appel(c);
    case SYS_execve: case SYS_execveat:
        return exec_appel(c);
    case SYS_brk: case SYS_mmap: case SYS_munmap: case SYS_mprotect: case SYS_msync: case SYS_mlock:
        return mman_appel(c);
    case SYS_getpid: case SYS_getppid: case SYS_getuid: case SYS_geteuid: case SYS_getgid: case SYS_getegid:
    case SYS_getgroups: case SYS_setgroups: case SYS_setreuid: case SYS_setregid: case SYS_setresuid:
    case SYS_setresgid: case SYS_getresuid: case SYS_getresgid: case SYS_setreuid_effectif: case SYS_setuid:
    case SYS_setgid: case SYS_setpgid: case SYS_getpgrp: case SYS_getpgid: case SYS_getsid: case SYS_setsid:
    case SYS_getlogin: case SYS_setlogin: case SYS_issetugid:
        return prot_appel(c);
    case SYS_getpriority: case SYS_setpriority: case SYS_getrlimit: case SYS_setrlimit:
        return resource_appel(c);
    case SYS_uname: case SYS_reboot: case SYS_arret:
        return xxx_appel(c);
    case SYS_fichiers: case SYS_procliste: case SYS_meminfo:
        return info_appel(c);
    case SYS_getrandom:
        return random_appel(c);
    case SYS_socket: case SYS_connect: case SYS_accept: case SYS_accept4: case SYS_sendto: case SYS_recvfrom: case SYS_sendmsg:
    case SYS_recvmsg: case SYS_shutdown: case SYS_bind: case SYS_listen: case SYS_getsockname: case SYS_getpeername:
    case SYS_socketpair: case SYS_setsockopt: case SYS_getsockopt: return sock_appel(c);
    case SYS_shmget: case SYS_shmat: case SYS_shmctl: case SYS_shmdt: case SYS_semget: case SYS_semop: case SYS_semctl:
    case SYS_msgget: case SYS_msgsnd: case SYS_msgrcv: case SYS_msgctl:
        return ipc_appel(c);
    case SYS_set_robust_list: case SYS_fil_cree: case SYS_fil_fin: case SYS_futex: case SYS_fil_tls: case SYS_tkill: case SYS_gettid: case SYS_fil_sched: case SYS_fil_temps:
        return fil_appel(c->rax, a, b, d);
    case SYS_trace: return sys_trace((int)a);
    case SYS_acct: return compta_pose(a);
    case SYS_ptrace: return ptrace_appel((int)(a & 255), (int)(a >> 8), b, d);   /* a : demande + 256 * pid */
    case SYS_prof: return prof_pose(a);
    case SYS_etat: {
        struct etat_machine e;
        compta_etat(&e);
        return copyout(a, &e, sizeof e) ? -EFAULT : 0;
    }
    case SYS_msgbuf:        /* a : tampon, b : sa taille ; d = 1 efface (root) */
        if (d == 1) { if (cur->euid) return -EPERM; msgbuf_efface(); return 0; }
        if (d) return -EINVAL;
        return msgbuf_copie(a, b);
    case SYS_ktrace: return sys_ktrace(a, b, (int)d);
    case SYS_utrace: return sys_utrace(a, b);
    case SYS_umtx_op: return sys_umtx_op(a);
    case SYS_kinfo: return sys_kinfo(a, b, d);
    case SYS_procctl: return sys_procctl((int)a, (int)b, d);
    case SYS_kqueue: return sys_kqueue((int)a);
    case SYS_kevent: return sys_kevent((int)a, b);
    case SYS_gsync: return sys_gsync(a);
    case SYS_mach_clock: return sys_mach_clock((int)a, (int)b, d);
    case SYS_semaphore: return sys_semaphore(a);
    case SYS_mach_task: return sys_mach_task((int)a, (u32)b, d);
    case SYS_mib: return sys_mib(a, (long)b);
    case SYS_mach_objet: return sys_mach_objet(a, b);
    case SYS_pc_sample: return sys_pc_sample(a);
    case SYS_mach_port: return sys_mach_port((int)a, (u32)b, d);
    case SYS_mach_msg: return sys_mach_msg(a);
    case SYS_host_info: return sys_host_info(a, b, d);
    case SYS_sysctl: return sys_sysctl(a, (long)b, d);
    case SYS_zone_info: return sys_zone_info(a, b);
    case SYS_kenv: return sys_kenv((int)a, b, d, c->r10);
    case SYS_uuidgen: return sys_uuidgen(a, (int)b);
    }
    return -ENOSYS;
}
