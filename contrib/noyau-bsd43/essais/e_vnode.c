#include "essai.h"
#include "vnode.h"
int main(void)
{
    struct vnode *r = v_racine(), *usr = v_cree(r, "usr", 1), *autre = v_racine();
    struct vnode *x = v_cree(usr, "x", 0); static struct fdt f; char b[32];
    VERIFIE(x && v_resout(r, "/usr//x") == x && !v_resout(r, "/usr/y") && !v_cree(usr, "x", 0));
    int d = fd_ouvre(&f, x);
    VERIFIE(d == 0 && fd_ecrit(&f, d, "abc", 3) == 3 && fd_dup2(&f, d, 5) == 5 && fd_ecrit(&f, 5, "def", 3) == 3);
    fd_cherche(&f, d, 0);
    VERIFIE(fd_lit(&f, 5, b, 32) == 6 && !memcmp(b, "abcdef", 6));
    fd_cherche(&f, d, 10); fd_ecrit(&f, d, "z", 1); fd_cherche(&f, d, 6);
    VERIFIE(fd_lit(&f, d, b, 32) == 5 && !memcmp(b, "\0\0\0\0z", 5));       /* trou */
    char u[] = "un ", v[] = "deux", p[3], q[8];
    struct morceau w[2] = { { u, 3 }, { v, 4 } }, l[2] = { { p, 3 }, { q, 8 } };
    int e = fd_ouvre(&f, v_cree(r, "y", 0));
    VERIFIE(fd_writev(&f, e, w, 2) == 7 && fd_cherche(&f, e, 0) == 0 && fd_readv(&f, e, l, 2) == 7 && !memcmp(q, "deux", 4));
    int n = fd_ouvre(&f, v_nul(r, "null"));
    VERIFIE(fd_ecrit(&f, n, "rien", 4) == 4 && fd_lit(&f, n, b, 4) == 0);
    v_cree(autre, "cd", 0);
    VERIFIE(v_monte(usr, autre) == 0 && v_resout(r, "/usr/cd") && !v_resout(r, "/usr/x"));
    VERIFIE(fd_ferme(&f, d) == 0 && fd_lit(&f, d, b, 1) == -1 && fd_lit(&f, 5, b, 1) >= 0);
    v_detruit(r);
    return bilan("vnode");
}
