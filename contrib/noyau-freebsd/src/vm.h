/* Address spaces with copy-on-write fork and clock page replacement (ch. 6). */
#include <stddef.h>
#define VM_PSZ 64
#define VM_PAGES 16   /* virtual pages per space */
#define VM_FRAMES 8
struct frame { int ref, used; unsigned char data[VM_PSZ]; };
struct pte { int frame, swap; unsigned char present, swapped; };
struct space { struct pte pt[VM_PAGES]; };
struct vm { struct frame f[VM_FRAMES]; struct space *sp[8]; int nsp, hand, faults;
            unsigned char swap[128][VM_PSZ]; int swapref[128]; };
int vm_attach(struct vm *v, struct space *s);
int vm_write(struct vm *v, struct space *s, size_t addr, unsigned char c);
int vm_read(struct vm *v, struct space *s, size_t addr);       /* byte or -1 */
int vm_fork(struct vm *v, struct space *parent, struct space *child);
