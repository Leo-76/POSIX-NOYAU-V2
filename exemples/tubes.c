/* tubes : envoie des mots a la commande sort par un tube et lit le resultat
   par un second tube. */
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

static void echec(const char *quoi)
{
    perror(quoi);
    exit(1);
}

int main(void)
{
    const char *mots[] = { "poire", "abricot", "mangue", "cerise" };
    int vers[2], retour[2];

    if (pipe(vers) != 0 || pipe(retour) != 0)
        echec("pipe");

    pid_t fils = fork();
    if (fils < 0)
        echec("fork");
    if (fils == 0) {
        dup2(vers[0], STDIN_FILENO);
        dup2(retour[1], STDOUT_FILENO);
        close(vers[0]);
        close(vers[1]);
        close(retour[0]);
        close(retour[1]);
        execlp("sort", "sort", (char *)NULL);
        echec("sort");
    }
    close(vers[0]);
    close(retour[1]);

    FILE *envoi = fdopen(vers[1], "w");
    if (!envoi)
        echec("fdopen");
    for (size_t i = 0; i < sizeof mots / sizeof mots[0]; i++)
        fprintf(envoi, "%s\n", mots[i]);
    fclose(envoi);              /* sort voit la fin de son entree */

    FILE *reponse = fdopen(retour[0], "r");
    if (!reponse)
        echec("fdopen");
    char ligne[64];
    int rang = 0;
    while (fgets(ligne, sizeof ligne, reponse))
        printf("%d. %s", ++rang, ligne);
    fclose(reponse);

    int etat;
    if (waitpid(fils, &etat, 0) != fils)
        echec("waitpid");
    printf("sort termine, code %d\n", WEXITSTATUS(etat));
    return 0;
}
