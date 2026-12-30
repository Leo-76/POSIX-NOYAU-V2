/* ar: create and maintain library archives (System V / GNU format, with symbol index). */
#include "common.h"
#include <elf.h>
#include <utime.h>
typedef struct { char *name; long long date; unsigned uid, gid, mode; size_t size; unsigned char *data; } Member;
static Member *members; static int nm_, cap;
static void add_member(Member m, int at) {
    if (nm_ == cap) members = xrealloc(members, (size_t)(cap = cap * 2 + 16) * sizeof *members);
    memmove(members + at + 1, members + at, (size_t)(nm_ - at) * sizeof *members);
    members[at] = m; nm_++;
}
static unsigned long long field(const char *p, int n, int base) { char b[24] = ""; memcpy(b, p, (size_t)n); return strtoull(b, NULL, base); }
static void load(const char *archive) {
    FILE *f = fopen(archive, "r");
    if (!f) die(1, "%s: %s", archive, strerror(errno));
    char magic[8];
    if (fread(magic, 1, 8, f) != 8 || memcmp(magic, "!<arch>\n", 8)) die(1, "%s: not an archive", archive);
    char *names = NULL; size_t names_len = 0;
    char h[60];
    while (fread(h, 1, 60, f) == 60) {
        if (h[58] != '`' || h[59] != '\n') die(1, "%s: malformed archive", archive);
        size_t size = (size_t)field(h + 48, 10, 10);
        unsigned char *data = xrealloc(NULL, size + 1);
        if (fread(data, 1, size, f) != size) die(1, "%s: truncated archive", archive);
        data[size] = 0;
        if (size & 1) getc(f);
        if (!memcmp(h, "/ ", 2) || !memcmp(h, "/SYM64/", 7)) { free(data); continue; }
        if (!memcmp(h, "//", 2)) { names = (char *)data; names_len = size; continue; }
        Member m = {0};
        if (h[0] == '/' && isdigit((unsigned char)h[1])) {
            size_t off = (size_t)field(h + 1, 15, 10);
            if (off >= names_len) die(1, "%s: bad long name", archive);
            m.name = strndup(names + off, strcspn(names + off, "\n"));
        } else m.name = strndup(h, 16);
        size_t l = strlen(m.name);
        while (l && m.name[l - 1] == ' ') m.name[--l] = 0;
        if (l && m.name[l - 1] == '/') m.name[--l] = 0;
        m.date = (long long)field(h + 16, 12, 10); m.uid = (unsigned)field(h + 28, 6, 10); m.gid = (unsigned)field(h + 34, 6, 10);
        m.mode = (unsigned)field(h + 40, 8, 8); m.size = size; m.data = data;
        add_member(m, nm_);
    }
    fclose(f);
}
/* global symbols defined by a 64-bit ELF relocatable member */
static void symbols(const Member *m, FILE *out, size_t *count, unsigned long **owners, int index) {
    if (m->size < sizeof(Elf64_Ehdr) || memcmp(m->data, ELFMAG, 4) || m->data[EI_CLASS] != ELFCLASS64) return;
    Elf64_Ehdr e; memcpy(&e, m->data, sizeof e);
    if (e.e_shoff + (size_t)e.e_shnum * sizeof(Elf64_Shdr) > m->size) return;
    Elf64_Shdr *sh = xrealloc(NULL, (size_t)e.e_shnum * sizeof *sh);
    memcpy(sh, m->data + e.e_shoff, (size_t)e.e_shnum * sizeof *sh);
    for (int i = 0; i < e.e_shnum; i++) {
        if (sh[i].sh_type != SHT_SYMTAB || sh[i].sh_link >= e.e_shnum) continue;
        const char *str = (const char *)m->data + sh[sh[i].sh_link].sh_offset;
        for (size_t k = 1; k < sh[i].sh_size / sizeof(Elf64_Sym); k++) {
            Elf64_Sym s; memcpy(&s, m->data + sh[i].sh_offset + k * sizeof s, sizeof s);
            int bind = ELF64_ST_BIND(s.st_info);
            if ((bind != STB_GLOBAL && bind != STB_WEAK) || s.st_shndx == SHN_UNDEF) continue;
            fputs(str + s.st_name, out); putc(0, out);
            *owners = xrealloc(*owners, (*count + 1) * sizeof **owners);
            (*owners)[(*count)++] = (unsigned long)index;
        }
    }
    free(sh);
}
static void header(FILE *f, const char *name, const Member *m, size_t size, int special) {
    if (special) fprintf(f, "%-16s%-32s%-10zu`\n", name, "", size);
    else fprintf(f, "%-16s%-12lld%-6u%-6u%-8o%-10zu`\n", name, m->date, m->uid % 1000000, m->gid % 1000000, m->mode, size);
}
static void be32(FILE *f, unsigned long v) { for (int s = 24; s >= 0; s -= 8) putc((int)(v >> s & 0xff), f); }
static void save(const char *archive) {
    char *longs = NULL; size_t longs_len = 0;
    FILE *lf = open_memstream(&longs, &longs_len);
    char (*names)[24] = xrealloc(NULL, (size_t)(nm_ + 1) * sizeof *names);
    for (int i = 0; i < nm_; i++) {
        if (strlen(members[i].name) <= 15) snprintf(names[i], 24, "%s/", members[i].name);
        else { fflush(lf); snprintf(names[i], 24, "/%zu", longs_len); fprintf(lf, "%s/\n", members[i].name); }
    }
    fclose(lf);
    char *sym = NULL; size_t sym_len = 0, nsym = 0; unsigned long *owners = NULL;
    FILE *sf = open_memstream(&sym, &sym_len);
    for (int i = 0; i < nm_; i++) symbols(&members[i], sf, &nsym, &owners, i);
    fclose(sf);
    size_t index_size = nsym ? 4 + 4 * nsym + sym_len : 0;
    size_t pos = 8 + (nsym ? 60 + index_size + (index_size & 1) : 0) + (longs_len ? 60 + longs_len + (longs_len & 1) : 0);
    unsigned long *offsets = xrealloc(NULL, (size_t)(nm_ + 1) * sizeof *offsets);
    for (int i = 0; i < nm_; i++) { offsets[i] = pos; pos += 60 + members[i].size + (members[i].size & 1); }
    FILE *f = fopen(archive, "w");
    if (!f) die(1, "%s: %s", archive, strerror(errno));
    fputs("!<arch>\n", f);
    if (nsym) {
        header(f, "/", NULL, index_size, 1);
        be32(f, nsym);
        for (size_t k = 0; k < nsym; k++) be32(f, offsets[owners[k]]);
        fwrite(sym, 1, sym_len, f);
        if (index_size & 1) putc('\n', f);
    }
    if (longs_len) { header(f, "//", NULL, longs_len, 1); fwrite(longs, 1, longs_len, f); if (longs_len & 1) putc('\n', f); }
    for (int i = 0; i < nm_; i++) {
        header(f, names[i], &members[i], members[i].size, 0);
        fwrite(members[i].data, 1, members[i].size, f);
        if (members[i].size & 1) putc('\n', f);
    }
    if (fclose(f)) die(1, "%s: write error", archive);
}
static const char *base_of(const char *p) { const char *b = strrchr(p, '/'); return b ? b + 1 : p; }
static int find(const char *name) { for (int i = 0; i < nm_; i++) if (!strcmp(members[i].name, base_of(name))) return i; return -1; }
static int read_file(const char *path, Member *m) {
    FILE *f = fopen(path, "r");
    struct stat s;
    if (!f || fstat(fileno(f), &s)) { warn(path); if (f) fclose(f); return -1; }
    *m = (Member){xstrdup(base_of(path)), (long long)s.st_mtime, s.st_uid, s.st_gid, s.st_mode, (size_t)s.st_size, xrealloc(NULL, (size_t)s.st_size + 1)};
    if (fread(m->data, 1, m->size, f) != m->size) { warn(path); fclose(f); return -1; }
    fclose(f);
    return 0;
}
int main(int argc, char **argv) {
    prog = "ar";
    if (argc < 3) die(1, "usage: ar -d|-m|-p|-q|-r|-t|-x [-abciusv] [posname] archive [file...]");
    char key = 0, pos = 0;
    int verbose = 0, quiet = 0, newer = 0, keep_existing = 0;
    int i = 1;
    do {
        for (const char *p = argv[i] + (argv[i][0] == '-'); *p; p++) {
            if (strchr("dmpqrtx", *p)) key = *p; else if (*p == 'v') verbose = 1; else if (*p == 'c') quiet = 1; else if (*p == 'u') newer = 1;
            else if (*p == 'a') pos = 'a'; else if (*p == 'b' || *p == 'i') pos = 'b'; else if (*p == 'C') keep_existing = 1; else if (*p != 's' && *p != 'T') die(1, "unknown option %c", *p);
        }
        i++;
    } while (i < argc && argv[i][0] == '-' && argv[i][1]);
    const char *posname = pos && i < argc ? argv[i++] : NULL;
    if (i >= argc) die(1, "missing archive name");
    const char *archive = argv[i++];
    char **files = argv + i; int nf = argc - i;
    struct stat st;
    int exists = !stat(archive, &st);
    if (exists) load(archive);
    else if (key != 'r' && key != 'q') die(1, "%s: %s", archive, strerror(errno));
    else if (!quiet) fprintf(stderr, "ar: creating %s\n", archive);
    int at = nm_;
    if (posname) { int k = find(posname); if (k < 0) die(1, "%s: not in the archive", posname); at = pos == 'a' ? k + 1 : k; }
    if (key == 'r' || key == 'q') {
        for (int k = 0; k < nf; k++) {
            Member m;
            if (read_file(files[k], &m)) continue;
            int old = key == 'r' ? find(m.name) : -1;
            if (old >= 0) {
                if (newer && m.date <= members[old].date) continue;
                members[old] = m;
                if (verbose) printf("r - %s\n", files[k]);
            } else { add_member(m, at); at++; if (verbose) printf("a - %s\n", files[k]); }
        }
        save(archive);
    } else if (key == 'd' || key == 'm') {
        Member *moved = xrealloc(NULL, (size_t)(nf + 1) * sizeof *moved); int n = 0;
        for (int k = 0; k < nf; k++) {
            int j = find(files[k]);
            if (j < 0) { fprintf(stderr, "ar: %s: not in the archive\n", files[k]); status = 1; continue; }
            moved[n++] = members[j];
            memmove(members + j, members + j + 1, (size_t)(nm_ - j - 1) * sizeof *members); nm_--;
            if (j < at) at--;
            if (verbose) printf("%c - %s\n", key, files[k]);
        }
        if (key == 'm') { if (!posname) at = nm_; for (int k = 0; k < n; k++) add_member(moved[k], at++); }
        save(archive);
    } else {
        for (int k = 0; k < (nf ? nf : nm_); k++) {
            int j = nf ? find(files[k]) : k;
            if (j < 0) { fprintf(stderr, "ar: %s: not in the archive\n", files[k]); status = 1; continue; }
            Member *m = &members[j];
            if (key == 't') {
                if (!verbose) { puts(m->name); continue; }
                char perms[10] = "rwxrwxrwx", date[32];
                for (int b = 0; b < 9; b++) if (!(m->mode & (0400u >> b))) perms[b] = '-';
                time_t t = (time_t)m->date;
                strftime(date, sizeof date, "%b %e %H:%M %Y", localtime(&t));
                printf("%s %u/%u %zu %s %s\n", perms, m->uid, m->gid, m->size, date, m->name);
            } else if (key == 'p') {
                if (verbose) printf("\n<%s>\n\n", m->name);
                fwrite(m->data, 1, m->size, stdout);
            } else {
                if (strchr(m->name, '/') || !strcmp(m->name, "..") || (keep_existing && !access(m->name, F_OK))) continue;
                FILE *f = fopen(m->name, "w");
                if (!f) { warn(m->name); continue; }
                fwrite(m->data, 1, m->size, f);
                fclose(f);
                chmod(m->name, m->mode & 0777);
                if (verbose) printf("x - %s\n", m->name);
            }
        }
    }
    return finish();
}
