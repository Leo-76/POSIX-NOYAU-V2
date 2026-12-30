/* arguments : options avec getopt, puis somme des nombres donnes.
   Usage : arguments [-v] [-n nom] nombre... */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    const char *nom = "somme";
    int bavard = 0, c;

    while ((c = getopt(argc, argv, "vn:")) != -1) {
        switch (c) {
        case 'v':
            bavard = 1;
            break;
        case 'n':
            nom = optarg;
            break;
        default:
            fprintf(stderr, "usage : arguments [-v] [-n nom] nombre...\n");
            return 2;
        }
    }

    long somme = 0;
    for (int i = optind; i < argc; i++) {
        char *fin;
        long v = strtol(argv[i], &fin, 10);
        if (fin == argv[i] || *fin != '\0') {
            fprintf(stderr, "arguments : %s n'est pas un nombre\n", argv[i]);
            return 1;
        }
        if (bavard)
            printf("ajoute %ld\n", v);
        somme += v;
    }
    printf("%s = %ld\n", nom, somme);
    return 0;
}
