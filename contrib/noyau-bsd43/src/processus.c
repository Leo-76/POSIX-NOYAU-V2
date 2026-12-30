#include <string.h>
#include "processus.h"
static int vif(struct table *t, int pid) { return pid > 0 && pid < PMAX && (t->p[pid].etat == E_VIF || t->p[pid].etat == E_ARRETE); }
void pr_init(struct table *t)
{
    memset(t, 0, sizeof *t);
    t->p[1] = (struct processus){ .etat = E_VIF, .groupe = 1, .session = 1 };
    t->avant_plan = 1;
}
int pr_fork(struct table *t, int pid)
{
    if (!vif(t, pid)) return -1;
    for (int i = 2; i < PMAX; i++) if (t->p[i].etat == E_LIBRE) {
        t->p[i] = t->p[pid];
        t->p[i].parent = pid; t->p[i].etat = E_VIF; t->p[i].attente = 0;
        return i;
    }
    return -1;
}
int pr_exec(struct table *t, int pid) { if (!vif(t, pid)) return -1; t->p[pid].attrapes = 0; return 0; }
void pr_exit(struct table *t, int pid, int code)
{
    if (!vif(t, pid) || pid == 1) return;
    for (int i = 2; i < PMAX; i++)              /* les orphelins sont adoptes par init */
        if (t->p[i].etat != E_LIBRE && t->p[i].parent == pid) t->p[i].parent = 1;
    t->p[pid].etat = E_ZOMBIE; t->p[pid].code = code;
    pr_kill(t, t->p[pid].parent, SCHLD);
}
int pr_wait(struct table *t, int pid, int *code)
{
    int fils = 0;
    for (int i = 2; i < PMAX; i++) {
        if (t->p[i].etat == E_LIBRE || t->p[i].parent != pid) continue;
        fils = 1;
        if (t->p[i].etat == E_ZOMBIE) { if (code) *code = t->p[i].code; t->p[i].etat = E_LIBRE; return i; }
    }
    return fils ? 0 : -1;
}
static void envoie(struct table *t, int pid, int s)
{
    struct processus *p = &t->p[pid];
    if (s == SKILL) { pr_exit(t, pid, 128 + s); return; }
    if (s == SSTOP) { p->etat = E_ARRETE; return; }
    if (s == SCONT) p->etat = E_VIF;
    if (p->ignores & SIG(s)) return;
    if ((p->attrapes | p->masque) & SIG(s)) { p->attente |= SIG(s); return; }
    if (s == SCHLD || s == SCONT) return;        /* action par defaut : rien */
    if (s == STTIN) { p->etat = E_ARRETE; return; }
    pr_exit(t, pid, 128 + s);
}
int pr_kill(struct table *t, int pid, int s)
{
    if (s <= 0 || s >= NSIG_) return -1;
    if (pid > 0) { if (!vif(t, pid)) return -1; envoie(t, pid, s); return 0; }
    int n = 0;
    for (int i = 2; i < PMAX; i++) if (vif(t, i) && t->p[i].groupe == -pid) { envoie(t, i, s); n++; }
    return n ? 0 : -1;
}
int pr_livre(struct table *t, int pid)
{
    if (!vif(t, pid) || t->p[pid].etat != E_VIF) return 0;
    struct processus *p = &t->p[pid];
    for (int s = 1; s < NSIG_; s++) if (p->attente & ~p->masque & SIG(s)) {
        p->attente &= ~SIG(s);
        if (p->attrapes & SIG(s)) return s;
        envoie(t, pid, s);                       /* debloque sans gestionnaire : action par defaut */
        if (!vif(t, pid)) return 0;
    }
    return 0;
}
int pr_setpgid(struct table *t, int pid, int g)
{
    if (!vif(t, pid)) return -1;
    if (!g) g = pid;
    if (t->p[pid].session == pid) return -1;     /* un chef de session ne change pas de groupe */
    if (g != pid) {
        int ok = 0;
        for (int i = 1; i < PMAX; i++) ok |= vif(t, i) && t->p[i].groupe == g && t->p[i].session == t->p[pid].session;
        if (!ok) return -1;
    }
    t->p[pid].groupe = g;
    return 0;
}
int pr_setsid(struct table *t, int pid)
{
    if (!vif(t, pid)) return -1;
    for (int i = 1; i < PMAX; i++) if (vif(t, i) && t->p[i].groupe == pid) return -1;
    t->p[pid].groupe = t->p[pid].session = pid;
    return pid;
}
int pr_lit_terminal(struct table *t, int pid)
{
    if (!vif(t, pid)) return -1;
    if (t->p[pid].groupe == t->avant_plan) return 0;
    pr_kill(t, -t->p[pid].groupe, STTIN);
    return -1;
}
