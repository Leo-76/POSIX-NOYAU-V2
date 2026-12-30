void page_free(void *v) { if (--refs[(u64)v / PAGE]) return; buddy_free(&pages, (int)((u64)v / PAGE)); n_libres++; vm_compteurs.rendues++; }
