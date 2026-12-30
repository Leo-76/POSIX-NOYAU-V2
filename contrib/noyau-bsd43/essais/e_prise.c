#include "essai.h"
#include "prise.h"
int main(void)
{
    static struct domaine d; so_init(&d); char b[64]; int droit;
    int e = so_cree(&d, PR_FLUX), c = so_cree(&d, PR_FLUX);
    VERIFIE(so_connecte(&d, c, "/tmp/s") == -1);
    VERIFIE(!so_lie(&d, e, "/tmp/s") && !so_ecoute(&d, e, 2) && !so_connecte(&d, c, "/tmp/s"));
    int s = so_accepte(&d, e);
    VERIFIE(s >= 0 && so_recoit(&d, s, b, 64, 0) == -2);
    so_envoie(&d, c, "bon", 3, -1); so_envoie(&d, c, "jour", 4, -1);
    VERIFIE(so_recoit(&d, s, b, 2, 0) == 2 && so_recoit(&d, s, b + 2, 60, 0) == 5 && !memcmp(b, "bonjour", 7));
    so_envoie(&d, s, "fd", 2, 9);
    VERIFIE(so_recoit(&d, c, b, 64, &droit) == 2 && droit == 9);        /* descripteur passe */
    so_ferme(&d, c);
    VERIFIE(so_recoit(&d, s, b, 64, 0) == 0 && so_envoie(&d, s, "x", 1, -1) == -1);
    int u = so_cree(&d, PR_DGRAM), v = so_cree(&d, PR_DGRAM);
    so_lie(&d, v, "v");
    so_envoie_a(&d, u, "premier", 7, "v"); so_envoie_a(&d, u, "second", 6, "v");
    VERIFIE(so_recoit(&d, v, b, 3, 0) == 3 && so_recoit(&d, v, b, 64, 0) == 6);   /* limites gardees */
    return bilan("prise");
}
