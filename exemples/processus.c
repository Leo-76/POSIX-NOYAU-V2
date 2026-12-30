/* processus : fork, exec et wait. Chaque fils rend un code que le pere relit. */
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define FILS 3

static pid_t dedouble(void)
{
    fflush(stdout);         /* sinon le fils reecrit le tampon du pere */
    pid_t p = fork();
    if (p < 0) {
        perror("fork");
        exit(1);
    }
    return p;
}

int main(void)
{
    pid_t pids[FILS];
    int partage = 100;

    for (int i = 0; i < FILS; i++) {
        pids[i] = dedouble();
        if (pids[i] == 0) {
            partage += i;           /* la copie du fils, pas celle du pere */
            _exit(partage - 90);
        }
    }
    for (int i = 0; i < FILS; i++) {
        int etat;
        if (waitpid(pids[i], &etat, 0) != pids[i] || !WIFEXITED(etat)) {
            perror("waitpid");
            return 1;
        }
        printf("fils %d : code %d\n", i, WEXITSTATUS(etat));
    }
    printf("chez le pere : %d\n", partage);

    if (dedouble() == 0) {
        execlp("echo", "echo", "message", "du", "programme", "echo", (char *)NULL);
        perror("execlp");
        _exit(127);
    }
    int etat;
    wait(&etat);
    printf("echo a rendu %d\n", WEXITSTATUS(etat));
    return 0;
}
