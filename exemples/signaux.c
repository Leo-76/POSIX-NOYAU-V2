/* signaux : sigaction, sigprocmask, sigsuspend, alarm et kill. */
#include <signal.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

static volatile sig_atomic_t recus, sonnerie;

static void compte(int s)
{
    (void)s;
    recus++;
}

static void reveil(int s)
{
    (void)s;
    sonnerie = 1;
}

int main(void)
{
    struct sigaction sa = { 0 };
    sigemptyset(&sa.sa_mask);
    sa.sa_handler = compte;
    sigaction(SIGUSR1, &sa, NULL);
    sa.sa_handler = reveil;
    sigaction(SIGALRM, &sa, NULL);

    /* bloque SIGUSR1 pour qu'il n'arrive que pendant sigsuspend */
    sigset_t bloque, avant;
    sigemptyset(&bloque);
    sigaddset(&bloque, SIGUSR1);
    sigprocmask(SIG_BLOCK, &bloque, &avant);

    fflush(stdout);
    pid_t fils = fork();
    if (fils < 0) {
        perror("fork");
        return 1;
    }
    if (fils == 0) {
        kill(getppid(), SIGUSR1);
        _exit(0);
    }
    while (recus == 0)
        sigsuspend(&avant);
    printf("SIGUSR1 recu %d fois\n", (int)recus);
    waitpid(fils, NULL, 0);

    raise(SIGUSR1);             /* reste en attente tant qu'il est bloque */
    printf("bloque : %d\n", (int)recus);
    sigprocmask(SIG_SETMASK, &avant, NULL);
    printf("debloque : %d\n", (int)recus);

    alarm(1);
    while (!sonnerie)
        pause();
    printf("alarme recue\n");

    fflush(stdout);
    fils = fork();
    if (fils == 0) {
        for (;;)
            pause();
    }
    kill(fils, SIGTERM);
    int etat;
    waitpid(fils, &etat, 0);
    if (WIFSIGNALED(etat) && WTERMSIG(etat) == SIGTERM)
        printf("fils arrete par SIGTERM\n");
    return 0;
}
