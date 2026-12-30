/* <signal.h>; every function is prefixed with px_. */
#ifndef PX_SIGNAL_H
#define PX_SIGNAL_H

#include <signal.h>
#include <sys/types.h>
#include <time.h>

int px_kill(pid_t pid, int sig);
int px_killpg(pid_t group, int sig);
void px_psiginfo(const siginfo_t *info, const char *message);
void px_psignal(int sig, const char *message);
int px_pthread_sigmask(int how, const sigset_t *restrict set, sigset_t *restrict old);
int px_raise(int sig);
int px_sig2str(int sig, char *str);
int px_sigaction(int sig, const struct sigaction *restrict act, struct sigaction *restrict old);
int px_sigaddset(sigset_t *set, int sig);
int px_sigaltstack(const stack_t *restrict stack, stack_t *restrict old);
int px_sigdelset(sigset_t *set, int sig);
int px_sigemptyset(sigset_t *set);
int px_sigfillset(sigset_t *set);
int px_sigismember(const sigset_t *set, int sig);
void (*px_signal(int sig, void (*handler)(int)))(int);
int px_sigpending(sigset_t *set);
int px_sigprocmask(int how, const sigset_t *restrict set, sigset_t *restrict old);
int px_sigqueue(pid_t pid, int sig, union sigval value);
int px_sigsuspend(const sigset_t *mask);
int px_sigtimedwait(const sigset_t *restrict set, siginfo_t *restrict info, const struct timespec *restrict timeout);
int px_sigwait(const sigset_t *restrict set, int *restrict sig);
int px_sigwaitinfo(const sigset_t *restrict set, siginfo_t *restrict info);
int px_str2sig(const char *restrict str, int *restrict sig);

void (*px_signal(int sig, void (*handler)(int)))(int);

#endif
