/* l'environnement du noyau, a la maniere de kenv(2) : des paires nom=valeur posees au demarrage,
   lues par tous, changees par root */
#include "k.h"
#include "kenv.h"

static struct { char nom[KENV_MNAMELEN], valeur[KENV_MVALLEN]; } env[KENV_MAX];     /* nom vide : libre */

static int cherche(const char *nom)
{
    for (int i = 0; i < KENV_MAX; i++)
        if (env[i].nom[0] && !strcmp(env[i].nom, nom)) return i;
    return -1;
}
static int contient_egal(const char *t)
{
    while (*t) if (*t++ == '=') return 1;
    return 0;
}
/* rend 0, ou -ENOSPC si la table est pleine */
int kenv_pose(const char *nom, const char *valeur)
{
    int i = cherche(nom);
    for (int k = 0; i < 0 && k < KENV_MAX; k++) if (!env[k].nom[0]) i = k;
    if (i < 0) return -ENOSPC;
    strlcpy(env[i].nom, nom, sizeof env[i].nom);
    strlcpy(env[i].valeur, valeur, sizeof env[i].valeur);
    return 0;
}
static long copie(u64 adresse, u64 place, const char *t, u64 n)
{
    if (n > place) n = place;
    return copyout(adresse, t, n) ? -EFAULT : (long)n;
}
/* DUMP : "nom=valeur\0" a la suite ; rend les octets ecrits, ou la place qu'il faut si adresse est nulle */
long sys_kenv(int action, u64 unom, u64 uvaleur, u64 taille)
{
    char nom[KENV_MNAMELEN], valeur[KENV_MVALLEN];
    if (action == KENV_DUMP) {
        u64 fait = 0;
        for (int i = 0; i < KENV_MAX; i++) {
            if (!env[i].nom[0]) continue;
            char ligne[KENV_MNAMELEN + KENV_MVALLEN + 1];
            u64 a = strlen(env[i].nom), b = strlen(env[i].valeur);
            memcpy(ligne, env[i].nom, a);
            ligne[a] = '=';
            memcpy(ligne + a + 1, env[i].valeur, b + 1);
            u64 n = a + b + 2;
            if (uvaleur) {
                if (fait + n > taille) break;
                if (copyout(uvaleur + fait, ligne, n)) return -EFAULT;
            }
            fait += n;
        }
        return fait;
    }
    if (action < KENV_GET || action > KENV_UNSET) return -EINVAL;
    if (action != KENV_GET && cur->euid) return -EPERM;
    long r = copyinstr(nom, unom, sizeof nom);
    if (r < 0) return r;
    if (!nom[0] || contient_egal(nom)) return -EINVAL;
    if (action == KENV_SET) {
        r = copyinstr(valeur, uvaleur, sizeof valeur);
        return r < 0 ? r : kenv_pose(nom, valeur);
    }
    int i = cherche(nom);
    if (i < 0) return -ENOENT;
    if (action == KENV_UNSET) { env[i].nom[0] = 0; return 0; }
    return copie(uvaleur, taille, env[i].valeur, strlen(env[i].valeur) + 1);
}
