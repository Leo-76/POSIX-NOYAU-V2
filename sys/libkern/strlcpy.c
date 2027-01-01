void strlcpy(char *d, const char *s, u64 n) { if (!n) return; while (--n && *s) *d++ = *s++; *d = 0; }
