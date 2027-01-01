void *memset(void *d, int v, u64 n) { u8 *a = d; while (n--) *a++ = (u8)v; return d; }
