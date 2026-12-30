/* fils : fils d'execution POSIX. Des producteurs remplissent une file bornee,
   un consommateur additionne ; mutex et conditions les accordent. */
#include <pthread.h>
#include <stdio.h>
#include <string.h>

#define PRODUCTEURS 4
#define PAR_FIL     1000
#define TAILLE      8

static int file[TAILLE], tete, nombre;
static pthread_mutex_t verrou = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t pas_vide = PTHREAD_COND_INITIALIZER;
static pthread_cond_t pas_plein = PTHREAD_COND_INITIALIZER;

static void *produit(void *arg)
{
    (void)arg;
    for (int i = 1; i <= PAR_FIL; i++) {
        pthread_mutex_lock(&verrou);
        while (nombre == TAILLE)
            pthread_cond_wait(&pas_plein, &verrou);
        file[(tete + nombre++) % TAILLE] = i;
        pthread_cond_signal(&pas_vide);
        pthread_mutex_unlock(&verrou);
    }
    return NULL;
}

static void *consomme(void *arg)
{
    long *somme = arg;
    for (int i = 0; i < PRODUCTEURS * PAR_FIL; i++) {
        pthread_mutex_lock(&verrou);
        while (nombre == 0)
            pthread_cond_wait(&pas_vide, &verrou);
        *somme += file[tete];
        tete = (tete + 1) % TAILLE;
        nombre--;
        pthread_cond_signal(&pas_plein);
        pthread_mutex_unlock(&verrou);
    }
    return NULL;
}

int main(void)
{
    pthread_t producteurs[PRODUCTEURS], consommateur;
    long somme = 0;

    int e = pthread_create(&consommateur, NULL, consomme, &somme);
    if (e) {
        fprintf(stderr, "pthread_create : %s\n", strerror(e));
        return 1;
    }
    for (int i = 0; i < PRODUCTEURS; i++) {
        e = pthread_create(&producteurs[i], NULL, produit, NULL);
        if (e) {
            fprintf(stderr, "pthread_create : %s\n", strerror(e));
            return 1;
        }
    }
    for (int i = 0; i < PRODUCTEURS; i++)
        pthread_join(producteurs[i], NULL);
    pthread_join(consommateur, NULL);

    printf("somme %ld, attendu %ld\n", somme, (long)PRODUCTEURS * PAR_FIL * (PAR_FIL + 1) / 2);
    return 0;
}
