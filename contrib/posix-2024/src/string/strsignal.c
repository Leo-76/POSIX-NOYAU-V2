/* strsignal - POSIX.1-2024, <string.h> */
#include "px_string.h"
#include <signal.h>
#include <stdio.h>

char *px_strsignal(int sig)
{
    static _Thread_local char unknown[32];

    switch (sig) {
    case SIGABRT: return "Aborted";
    case SIGALRM: return "Alarm clock";
    case SIGBUS: return "Bus error";
    case SIGCHLD: return "Child exited";
    case SIGCONT: return "Continued";
    case SIGFPE: return "Floating point exception";
    case SIGHUP: return "Hangup";
    case SIGILL: return "Illegal instruction";
    case SIGINT: return "Interrupt";
    case SIGKILL: return "Killed";
    case SIGPIPE: return "Broken pipe";
    case SIGQUIT: return "Quit";
    case SIGSEGV: return "Segmentation fault";
    case SIGSTOP: return "Stopped (signal)";
    case SIGTERM: return "Terminated";
    case SIGTSTP: return "Stopped";
    case SIGTTIN: return "Stopped (tty input)";
    case SIGTTOU: return "Stopped (tty output)";
    case SIGUSR1: return "User defined signal 1";
    case SIGUSR2: return "User defined signal 2";
    case SIGPROF: return "Profiling timer expired";
    case SIGSYS: return "Bad system call";
    case SIGTRAP: return "Trace/breakpoint trap";
    case SIGURG: return "Urgent I/O condition";
    case SIGVTALRM: return "Virtual timer expired";
    case SIGXCPU: return "CPU time limit exceeded";
    case SIGXFSZ: return "File size limit exceeded";
    default:
        snprintf(unknown, sizeof unknown, "Unknown signal %d", sig);
        return unknown;
    }
}
