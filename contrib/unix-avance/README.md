# APUE-3E

Implémentations en C (Linux) des programmes de *Advanced Programming in the UNIX
Environment*, 3e édition (Stevens & Rago). Le code est réécrit ; le livre n'est
ni copié ni inclus dans ce dépôt.

```
make          # bibliothèque build/libapue.a et programmes dans bin/
make check    # tests non interactifs (python3 pour la fausse imprimante)
```

## Contenu

| Dossier | Contenu |
|---|---|
| `lib/`, `include/` | erreurs, E/S, verrous, signaux, démons, passage de descripteurs, sockets, terminaux, pseudo-terminaux, `popen`, `system`, `sleep`, `abort` |
| `db/` | bibliothèque de base de données à verrouillage fin (ch. 20) |
| `server/` | serveurs d'ouverture de fichiers, deux versions, `select` et `poll` (ch. 17) |
| `pty/` | programme `pty` et `script` (ch. 19) |
| `print/` | démon d'impression IPP et client (ch. 21) |
| `chNN/` | les programmes des chapitres |
| `exercises/chNN/` | exercices : `REPONSES.md` et programmes `exN_M.c` |

## Programmes

| Fichier | Sujet |
|---|---|
| `ch01/getputc.c` | Fig 1.5 / 5.4: copy stdin to stdout with getc and putc |
| `ch01/hello.c` | Fig 1.6: print the process ID |
| `ch01/ls1.c` | Fig 1.3: list the names in a directory |
| `ch01/mycat1.c` | Fig 1.4 / 3.5: copy stdin to stdout with read and write |
| `ch01/shell1.c` | Fig 1.7 and 1.10: a minimal shell that survives SIGINT |
| `ch01/testerror.c` | Fig 1.8: strerror and perror |
| `ch01/uidgid.c` | Fig 1.9: print user and group IDs |
| `ch03/fileflags.c` | Fig 3.11: print the status flags of a descriptor |
| `ch03/hole.c` | Fig 3.2: create a file with a hole |
| `ch03/seek.c` | Fig 3.1: is standard input seekable? |
| `ch04/access.c` | Fig 4.8: access() checks against the real IDs |
| `ch04/changemod.c` | Fig 4.12: relative and absolute chmod |
| `ch04/devrdev.c` | Fig 4.25: print st_dev and st_rdev |
| `ch04/filetype.c` | Fig 4.3: print the type of each file |
| `ch04/ftw.c` | Fig 4.22: count the files of a hierarchy by type |
| `ch04/mycd.c` | Fig 4.23/4.24: chdir then getcwd |
| `ch04/umask.c` | Fig 4.9: effect of the file mode creation mask |
| `ch04/unlink.c` | Fig 4.16: an unlinked file lives until it is closed |
| `ch04/zap.c` | Fig 4.21: truncate files but keep their access and modification times |
| `ch05/buf.c` | Fig 5.11: how the standard streams are buffered (glibc) |
| `ch05/fgetsputs.c` | Fig 5.5: copy stdin to stdout with fgets and fputs |
| `ch05/memstr.c` | Fig 5.15: where a memory stream puts its null bytes |
| `ch05/mkstemp.c` | Fig 5.13: mkstemp needs a writable template |
| `ch05/tempfiles.c` | Fig 5.12: temporary files (tmpfile; mkdtemp replaces tmpnam) |
| `ch06/getpwnam.c` | Fig 6.2: getpwnam written with the sequential functions |
| `ch06/strftime.c` | Fig 6.11: formatting times with strftime |
| `ch07/cmd.c` | Fig 7.9 and 7.11: recover from a deeply nested error with longjmp |
| `ch07/doatexit.c` | Fig 7.3: exit handlers run in reverse order of registration |
| `ch07/echoarg.c` | Fig 7.4: echo the command line arguments |
| `ch07/getrlimit.c` | Fig 7.16: print the resource limits |
| `ch07/jmpvars.c` | Fig 7.13: which variables keep their value after longjmp |
| `ch07/openbuf.c` | Fig 7.14 done right: the stream buffer must outlive the function |
| `ch08/acctgen.c` | Fig 8.28: create a small process tree to be recorded by accounting |
| `ch08/acctprint.c` | Fig 8.29: print fields of the process accounting file |
| `ch08/echoall.c` | Fig 8.17: echo all arguments and environment strings |
| `ch08/exec1.c` | Fig 8.16: execle and execlp with echoall |
| `ch08/fork1.c` | Fig 8.1: child and parent have their own copies of memory |
| `ch08/fork2.c` | Fig 8.8: fork twice so init reaps the grandchild |
| `ch08/nice.c` | Fig 8.30: what a different nice value does to two counting loops |
| `ch08/printuids.c` | Fig 8.25: print real and effective user IDs |
| `ch08/system1.c` | Fig 8.23/8.24: call system() and report the status |
| `ch08/tellwait1.c` | Fig 8.12: output interleaves because of a race |
| `ch08/tellwait2.c` | Fig 8.13: the race removed with TELL/WAIT |
| `ch08/times1.c` | Fig 8.31: time the execution of each argument |
| `ch08/vfork1.c` | Fig 8.3: vfork borrows the parent's memory (undefined by POSIX, shown on Linux) |
| `ch08/wait1.c` | Fig 8.6: the different exit statuses |
| `ch09/orphan.c` | Fig 9.12: a stopped process group that becomes orphaned |
| `ch10/abort1.c` | Fig 10.25: abort still terminates when the handler returns |
| `ch10/critical.c` | Fig 10.15: block SIGQUIT around a critical region |
| `ch10/mask.c` | Fig 10.20: signal masks, sigsetjmp and siglongjmp |
| `ch10/read1.c` | Fig 10.10: read with a timeout through alarm (has a race) |
| `ch10/read2.c` | Fig 10.11: read with a timeout through longjmp |
| `ch10/reenter.c` | Fig 10.5: what NOT to do: a non-reentrant call inside a handler |
| `ch10/sigset.c` | Fig 10.12: sigaddset, sigdelset and sigismember on a bit mask |
| `ch10/sigtstp.c` | Fig 10.31: job control: save the terminal state around a stop |
| `ch10/sigusr.c` | Fig 10.2: one handler for SIGUSR1 and SIGUSR2 |
| `ch10/sleep2.c` | Fig 10.7-10.9: sleep built on alarm and longjmp, and what is wrong with it |
| `ch10/sleeptest.c` | Fig 10.29: the reliable sleep |
| `ch10/suspend1.c` | Fig 10.22: protect a region, then wait with sigsuspend |
| `ch10/suspend2.c` | Fig 10.23: wait with sigsuspend for a handler to set a flag |
| `ch10/systest.c` | Fig 10.26: a caller of system() that catches SIGINT and SIGCHLD |
| `ch11/badexit.c` | Fig 11.4 corrected: never return the address of an automatic variable |
| `ch11/barrier.c` | Fig 11.16: sort in parallel, then merge after a barrier |
| `ch11/cleanup.c` | Fig 11.5: thread cleanup handlers |
| `ch11/condvar.c` | Fig 11.15: a message queue with a condition variable |
| `ch11/exitstatus.c` | Fig 11.3: fetch the exit status of threads |
| `ch11/hashref.c` | Fig 11.10-11.12: reference counted objects in a hash table with one mutex |
| `ch11/queue.c` | Fig 11.14: a job queue protected by a reader-writer lock |
| `ch11/threadid.c` | Fig 11.2: process and thread IDs of a new thread |
| `ch11/timedlock.c` | Fig 11.13: pthread_mutex_timedlock on a mutex already held |
| `ch12/atfork.c` | Fig 12.17: keep locks consistent across fork with pthread_atfork |
| `ch12/detach.c` | Fig 12.4: create a thread in the detached state |
| `ch12/getenv.c` | Fig 12.11-12.13: getenv, from non reentrant to thread-safe |
| `ch12/recursive.c` | Fig 12.6-12.8: timeouts managed with a recursive mutex |
| `ch12/sigwait.c` | Fig 12.16: one thread handles all signals synchronously |
| `ch13/reread.c` | Fig 13.7: a daemon thread that rereads its configuration on SIGHUP |
| `ch13/single.c` | Fig 13.6: only one copy of a daemon, through a record lock |
| `ch14/deadlock.c` | Fig 14.7: the kernel detects a record lock deadlock (EDEADLK) |
| `ch14/mandatory.c` | Fig 14.12: does the system enforce mandatory locking? |
| `ch14/mcopy.c` | Fig 14.27: copy a file with memory mapped I/O |
| `ch14/nonblockw.c` | Fig 14.1: a large nonblocking write, done by busy polling |
| `ch14/rot13aio.c` | Fig 14.21: the same filter with several asynchronous requests in flight |
| `ch14/rot13.c` | Fig 14.20: ROT-13 filter with ordinary read and write |
| `ch14/writev.c` | Fig 14.22/14.23: header plus body with writev versus two writes |
| `ch15/add2.c` | Fig 15.17: coprocess that adds two numbers, unbuffered I/O |
| `ch15/add2stdio.c` | Fig 15.19: the same with stdio, which needs line buffering on pipes |
| `ch15/coprocess.c` | Fig 15.18: drive a coprocess through two pipes |
| `ch15/devzero.c` | Fig 15.33: parent and child share memory mapped from /dev/zero |
| `ch15/fifoserver.c` | Fig 15.22/15.23: clients talk to a server through FIFOs |
| `ch15/msgqueue.c` | Section 15.7: XSI message queues, messages taken by type |
| `ch15/myuclc.c` | Fig 15.14: filter that lowercases, flushing at each newline |
| `ch15/pager1.c` | Fig 15.6: copy a file to the user's pager through a pipe |
| `ch15/pager2.c` | Fig 15.11: the same with popen |
| `ch15/pipe1.c` | Fig 15.5: send data from parent to child through a pipe |
| `ch15/popen1.c` | Fig 15.15: run input through the lowercasing filter |
| `ch15/semlock.c` | Section 15.8: an XSI semaphore as a lock, released by SEM_UNDO |
| `ch15/slocktest.c` | Fig 15.35: use the semaphore based lock from several threads |
| `ch15/tshm.c` | Fig 15.31: where the various kinds of data live |
| `ch16/addrinfo.c` | Fig 16.9: print what getaddrinfo returns |
| `ch16/byteorder.c` | Fig 16.5: byte order of the host |
| `ch16/ruptime.c` | Fig 16.16 and 16.19: client of the uptime servers |
| `ch16/ruptimed.c` | Fig 16.17, 16.18, 16.20, 16.22: uptime server, stream or datagram |
| `ch18/csize.c` | Fig 18.11: read and set the character size |
| `ch18/getpass.c` | Fig 18.17/18.18: read a password without echo from /dev/tty |
| `ch18/raw.c` | Fig 18.21: try the raw and cbreak terminal modes |
| `ch18/settty.c` | Fig 18.10: disable the interrupt character, change end of file to ^B |
| `ch18/ttyname.c` | Fig 18.12-18.16: ctermid, isatty and ttyname from their definitions |
| `ch18/winch.c` | Fig 18.22: follow the terminal window size |

## Impression

Configuration : `listen PORT`, `printer NOM HÔTE PORT`, `spool DOSSIER`, `retry SECONDES`.
`print [-t2lr] [-P nom] fichier`, puis `printq status | cancel ID | move ID NOM`.

## Écarts volontaires avec le livre

- Linux seulement : pas de variantes Solaris, FreeBSD, macOS ni STREAMS.
- `serv_accept` identifie le client avec `SO_PEERCRED` au lieu du fichier socket du client.
- `printd` n'écoute que sur la boucle locale (le protocole n'a pas d'authentification).
- Noms temporaires : `mkdtemp` remplace `tmpnam`.

## Limites

- Exercices : les réponses sont les nôtres, pas un corrigé officiel. Non vérifiés : la
  variante FreeBSD/macOS (5.7, 12.4), `vi` (18.3), NFS (20.8), la seconde plateforme
  (16.2), la mesure sur une nuit (10.10) ; 6.2 n'a pas été essayé en root.
- Les figures qui sont des tableaux ou des schémas n'ont pas de code, et toutes les
  variantes d'un même programme ne sont pas présentes (ex. sockets asynchrones,
  mémoire partagée entre processus sans parenté, sémaphores pour les mesures de temps).
- `printd` : testé seulement
  contre `tests/fakeipp.py`, jamais contre une vraie imprimante ; le décodage
  chunked et l'interrogation des options de l'imprimante n'ont pas de test.
- Non testés automatiquement : `acctprint` (il faut la comptabilité activée, root),
  `reenter`, et `opend2` lancé en root pour plusieurs utilisateurs.
- La mise en page des fichiers de la base `db/` n'est pas compatible avec celle du livre.
  Une base créée avant l'exercice 20.7 se convertit avec `ex20_10 -1`.
