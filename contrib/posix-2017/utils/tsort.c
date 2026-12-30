#include "common.h"
struct node { char *name; int npred, done, *succ, ns; };
static struct node *v; static int n;
static int find(const char *s) {
    for (int i = 0; i < n; i++) if (!strcmp(v[i].name, s)) return i;
    v = xrealloc(v, (size_t)(n + 1) * sizeof *v);
    v[n] = (struct node){xstrdup(s), 0, 0, NULL, 0};
    return n++;
}
int main(int argc, char **argv) {
    prog = "tsort";
    if (argc > 1 && !strcmp(argv[1], "--")) argv++, argc--;
    FILE *f = input(argc > 1 ? argv[1] : NULL);
    if (!f) return 1;
    char a[1024], b[1024];
    while (fscanf(f, "%1023s", a) == 1) {
        if (fscanf(f, "%1023s", b) != 1) die(1, "odd number of items");
        int x = find(a), y = find(b);
        if (x == y) continue;
        v[x].succ = xrealloc(v[x].succ, (size_t)(v[x].ns + 1) * sizeof(int));
        v[x].succ[v[x].ns++] = y;
        v[y].npred++;
    }
    release(f);
    int *queue = xrealloc(NULL, (size_t)(n + 1) * sizeof *queue), head = 0, tail = 0, left = n;
    for (int i = 0; i < n; i++) if (!v[i].npred) v[i].done = 1, queue[tail++] = i;
    while (left) {
        if (head == tail) {                    /* cycle: report it and break it at one node */
            int i = 0; while (v[i].done) i++;
            fprintf(stderr, "tsort: cycle in data at %s\n", v[i].name); status = 1;
            v[i].done = 1; queue[tail++] = i;
        }
        struct node *k = &v[queue[head++]];
        puts(k->name); left--;
        for (int j = 0; j < k->ns; j++) { struct node *s = &v[k->succ[j]]; if (!--s->npred && !s->done) s->done = 1, queue[tail++] = k->succ[j]; }
    }
    return finish();
}
