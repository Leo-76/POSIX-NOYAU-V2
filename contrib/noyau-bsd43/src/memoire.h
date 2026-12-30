/* Projections de fichiers, partagees ou privees, et copie a l'ecriture au fork */
#ifndef MEMOIRE_H
#define MEMOIRE_H
#define MP 256
#define MNP 16
struct page { int refs; unsigned char d[MP]; };
struct objet { struct page *p[MNP]; };                        /* un fichier */
struct espace { struct objet *o[MNP]; struct page *p[MNP]; char partage[MNP]; };
int  mm_projette(struct espace *e, int page, struct objet *o, int i, int partage);
int  mm_lit(struct espace *e, unsigned adr);
int  mm_ecrit(struct espace *e, unsigned adr, unsigned char x);
int  mm_fork(const struct espace *pere, struct espace *fils);
void mm_libere(struct espace *e);
void mm_objet_libere(struct objet *o);
#endif
