/* Binary buddy allocator for page frames (ch. 6). */
#define BD_MAXORDER 15          /* NOYAU-ESSAI : 128 Mio (10 a l origine) */
#define BD_PAGES (1 << BD_MAXORDER)
struct buddy { int next[BD_PAGES], prev[BD_PAGES], head[BD_MAXORDER + 1]; signed char order[BD_PAGES]; unsigned char isfree[BD_PAGES]; };
void buddy_init(struct buddy *b);
int buddy_alloc(struct buddy *b, int order);      /* first page or -1 */
int buddy_free(struct buddy *b, int page);        /* -1 on bad/double free */
