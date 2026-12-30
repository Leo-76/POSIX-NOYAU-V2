/* fichiers : ecrit un fichier, le complete, le relit, l'examine puis le supprime.
   Usage : fichiers [chemin] */
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static void echec(const char *quoi)
{
    perror(quoi);
    exit(1);
}

int main(int argc, char *argv[])
{
    const char *chemin = argc > 1 ? argv[1] : "/tmp/exemple.txt";

    /* appels systeme : open et write */
    int fd = open(chemin, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0)
        echec(chemin);
    const char *texte = "un\ndeux\ntrois\n";
    if (write(fd, texte, strlen(texte)) != (ssize_t)strlen(texte))
        echec("write");
    close(fd);

    /* bibliotheque standard : ajouter a la fin, relire ligne par ligne */
    FILE *f = fopen(chemin, "a");
    if (!f)
        echec(chemin);
    fprintf(f, "quatre\n");
    fclose(f);

    f = fopen(chemin, "r");
    if (!f)
        echec(chemin);
    char ligne[128];
    int n = 0;
    while (fgets(ligne, sizeof ligne, f))
        printf("%d: %s", ++n, ligne);
    fclose(f);

    struct stat st;
    if (stat(chemin, &st) != 0)
        echec("stat");
    printf("taille %ld, droits %o\n", (long)st.st_size, (unsigned)(st.st_mode & 0777));

    /* lecture a une position donnee */
    fd = open(chemin, O_RDONLY);
    if (fd < 0)
        echec(chemin);
    char mot[5] = "";
    if (lseek(fd, 3, SEEK_SET) != 3 || read(fd, mot, 4) != 4)
        echec("lseek");
    printf("a la position 3 : %s\n", mot);
    close(fd);

    if (unlink(chemin) != 0)
        echec("unlink");
    if (open(chemin, O_RDONLY) < 0 && errno == ENOENT)
        printf("supprime\n");
    return 0;
}
