/* nm: list the symbols of ELF64 object files, executables and archives of them. */
#include "common.h"
#include <elf.h>
static int only_global, only_undef, full_names, portable, by_value, print_file, radix = 16, names_only_files;
typedef struct { const char *name; uint64_t value, size; char type; } Sym;
static int compare(const void *a, const void *b) {
    const Sym *x = a, *y = b;
    if (by_value && x->value != y->value) return x->value < y->value ? -1 : 1;
    int c = strcoll(x->name, y->name);
    return c ? c : x->value < y->value ? -1 : x->value > y->value;
}
static char kind(const Elf64_Sym *s, const Elf64_Shdr *sh, int nsh) {
    int bind = ELF64_ST_BIND(s->st_info), type = ELF64_ST_TYPE(s->st_info);
    char c;
    if (s->st_shndx == SHN_UNDEF) return bind == STB_WEAK ? (type == STT_OBJECT ? 'v' : 'w') : 'U';
    if (bind == STB_GNU_UNIQUE) return 'u';
    if (type == STT_GNU_IFUNC) return 'i';
    if (bind == STB_WEAK) return type == STT_OBJECT ? 'V' : 'W';
    if (s->st_shndx == SHN_ABS) c = 'A';
    else if (s->st_shndx == SHN_COMMON) c = 'C';
    else if (s->st_shndx >= nsh) c = '?';
    else {
        const Elf64_Shdr *h = &sh[s->st_shndx];
        if (h->sh_type == SHT_NOBITS) c = 'B';
        else if (h->sh_flags & SHF_EXECINSTR) c = 'T';
        else if (h->sh_flags & SHF_WRITE) c = 'D';
        else if (h->sh_flags & SHF_ALLOC) c = 'R';
        else c = 'N';
    }
    return bind == STB_LOCAL && c != 'N' ? (char)tolower(c) : c;
}
static void number_out(uint64_t v, int width) {
    if (radix == 16) printf("%0*llx", width, (unsigned long long)v);
    else if (radix == 8) printf("%0*llo", width, (unsigned long long)v);
    else printf("%0*llu", width, (unsigned long long)v);
}
static void object(const char *file, const char *member, const unsigned char *d, size_t len) {
    Elf64_Ehdr e;
    const char *shown = member ? member : file;
    if (len < sizeof e || memcmp(d, ELFMAG, 4) || d[EI_CLASS] != ELFCLASS64) { fprintf(stderr, "nm: %s: file format not recognized\n", shown); status = 1; return; }
    memcpy(&e, d, sizeof e);
    if (e.e_shoff > len || (size_t)e.e_shnum * sizeof(Elf64_Shdr) > len - e.e_shoff) { fprintf(stderr, "nm: %s: truncated\n", shown); status = 1; return; }
    Elf64_Shdr *sh = xrealloc(NULL, (size_t)e.e_shnum * sizeof *sh + 1);
    memcpy(sh, d + e.e_shoff, (size_t)e.e_shnum * sizeof *sh);
    Sym *v = NULL; size_t n = 0;
    int found = 0;
    for (int i = 0; i < e.e_shnum; i++) {
        if (sh[i].sh_type != SHT_SYMTAB || sh[i].sh_link >= e.e_shnum || sh[i].sh_offset + sh[i].sh_size > len) continue;
        found = 1;
        const char *str = (const char *)d + sh[sh[i].sh_link].sh_offset;
        for (size_t k = 1; k < sh[i].sh_size / sizeof(Elf64_Sym); k++) {
            Elf64_Sym s; memcpy(&s, d + sh[i].sh_offset + k * sizeof s, sizeof s);
            int type = ELF64_ST_TYPE(s.st_info), bind = ELF64_ST_BIND(s.st_info);
            const char *name = str + s.st_name;
            if (type == STT_FILE || type == STT_SECTION || !*name) continue;
            if (only_global && bind == STB_LOCAL) continue;
            if (only_undef && s.st_shndx != SHN_UNDEF) continue;
            v = xrealloc(v, (n + 1) * sizeof *v);
            v[n++] = (Sym){name, s.st_shndx == SHN_COMMON ? s.st_size : s.st_value, s.st_size, kind(&s, sh, e.e_shnum)};
        }
    }
    if (!found) fprintf(stderr, "nm: %s: no symbols\n", shown);
    qsort(v ? v : (Sym *)sh, n, sizeof *v, compare);
    if (names_only_files && !print_file && !full_names) { if (portable) printf("%s%s%s%s:\n", file, member ? "[" : "", member ? member : "", member ? "]" : ""); else printf("\n%s:\n", shown); }
    for (size_t i = 0; i < n; i++) {
        int undef = v[i].type == 'U' || v[i].type == 'w' || v[i].type == 'v';
        if (print_file || full_names) { printf("%s:", file); if (member) printf("%s:", member); if (portable) putchar(' '); }
        if (portable) {
            printf("%s %c", v[i].name, v[i].type);
            if (!undef) { putchar(' '); number_out(v[i].value, 1); putchar(' '); if (v[i].size) number_out(v[i].size, 1); } else printf("         ");
            putchar('\n');
        } else {
            if (undef) printf("%16s", ""); else number_out(v[i].value, 16);
            printf(" %c %s\n", v[i].type, v[i].name);
        }
    }
    free(v); free(sh);
}
int main(int argc, char **argv) {
    prog = "nm";
    setlocale(LC_COLLATE, "");
    int c;
    while ((c = getopt(argc, argv, "APefgouvxt:")) != -1) {
        switch (c) {
        case 'A': full_names = 1; break; case 'P': portable = 1; break; case 'g': only_global = 1; break; case 'u': only_undef = 1; break;
        case 'v': by_value = 1; break; case 'o': radix = 8; break; case 'x': radix = 16; break; case 'e': case 'f': break;
        case 't': radix = *optarg == 'o' ? 8 : *optarg == 'd' ? 10 : 16; break;
        default: return 1;
        }
    }
    static char *def[] = {"a.out"};
    char **files = optind < argc ? argv + optind : def;
    int nf = optind < argc ? argc - optind : 1;
    for (int i = 0; i < nf; i++) {
        FILE *f = fopen(files[i], "r");
        if (!f) { warn(files[i]); continue; }
        unsigned char *d = NULL; size_t n = 0, cap = 0, r;
        do { if (n + 65536 > cap) d = xrealloc(d, cap = cap * 2 + 131072); r = fread(d + n, 1, 65536, f); n += r; } while (r);
        fclose(f);
        if (n >= 8 && !memcmp(d, "!<arch>\n", 8)) {
            const char *longs = NULL; size_t llen = 0;
            for (size_t at = 8; at + 60 <= n;) {
                const char *h = (const char *)d + at;
                size_t size = strtoull(h + 48, NULL, 10);
                const unsigned char *data = d + at + 60;
                if (size > n - at - 60) break;
                if (!memcmp(h, "//", 2)) longs = (const char *)data, llen = size;
                else if (memcmp(h, "/ ", 2) && memcmp(h, "/SYM64/", 7)) {
                    char name[PATH_MAX];
                    if (h[0] == '/' && longs && strtoul(h + 1, NULL, 10) < llen) { const char *s = longs + strtoul(h + 1, NULL, 10); snprintf(name, sizeof name, "%.*s", (int)strcspn(s, "/\n"), s); }
                    else snprintf(name, sizeof name, "%.*s", (int)strcspn(h, "/") < 16 ? (int)strcspn(h, "/") : 16, h);
                    names_only_files = 1;
                    object(files[i], name, data, size);
                }
                at += 60 + size + (size & 1);
            }
        } else { names_only_files = nf > 1; object(files[i], NULL, d, n); }
        free(d);
    }
    return finish();
}
