#include "essai.h"
#include "processus.h"
int main(void)
{
    struct table t; pr_init(&t); int c = 0;
    int sh = pr_fork(&t, 1), a = pr_fork(&t, sh), b = pr_fork(&t, sh);
    VERIFIE(sh > 1 && a > sh && pr_wait(&t, sh, &c) == 0 && pr_wait(&t, a, &c) == -1);
    pr_exit(&t, a, 7);
    VERIFIE(pr_wait(&t, sh, &c) == a && c == 7);
    VERIFIE(pr_setpgid(&t, b, 0) == 0 && t.p[b].groupe == b);
    int d = pr_fork(&t, sh); pr_setpgid(&t, d, b);
    VERIFIE(pr_lit_terminal(&t, d) == -1 && t.p[b].etat == E_ARRETE && t.p[d].etat == E_ARRETE);   /* tache de fond */
    t.avant_plan = b;
    pr_kill(&t, -b, SCONT);
    VERIFIE(pr_lit_terminal(&t, b) == 0 && t.p[d].etat == E_VIF);
    t.p[b].attrapes = SIG(SINT); t.p[b].masque = SIG(SINT);
    pr_kill(&t, b, SINT);
    VERIFIE(pr_livre(&t, b) == 0);                       /* masque */
    t.p[b].masque = 0;
    VERIFIE(pr_livre(&t, b) == SINT && pr_livre(&t, b) == 0);
    pr_exec(&t, b); pr_kill(&t, b, SINT);
    VERIFIE(t.p[b].etat == E_ZOMBIE && t.p[b].code == 128 + SINT);
    pr_exit(&t, sh, 0);
    VERIFIE(t.p[d].parent == 1);                         /* orphelin adopte */
    VERIFIE(pr_setsid(&t, d) == d && t.p[d].session == d && pr_setpgid(&t, d, 0) == -1);
    return bilan("processus");
}
