/* Allocateur buddy des pages physiques, repris de sys/hybride (BSD-KERNEL-DESIGN). */
#define BD_MAXORDER 18          /* 1 Gio : tout ce que le noyau adresse */
#define BD_PAGES (1 << BD_MAXORDER)
struct buddy { int next[BD_PAGES], prev[BD_PAGES], head[BD_MAXORDER + 1]; signed char order[BD_PAGES]; unsigned char isfree[BD_PAGES]; };
void buddy_init(struct buddy *b);                 /* rien de libre : les pages arrivent par buddy_donne */
void buddy_donne(struct buddy *b, int page);
int buddy_alloc(struct buddy *b, int order);      /* first page or -1 */
int buddy_free(struct buddy *b, int page);        /* -1 on bad/double free */
