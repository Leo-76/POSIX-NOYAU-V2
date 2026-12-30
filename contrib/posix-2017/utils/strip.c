/* strip: remove symbol tables and debugging sections from ELF64 executables and shared objects. */
#include "common.h"
#include <elf.h>
static void strip(const char *path) {
    FILE *f = fopen(path, "r");
    struct stat st;
    if (!f || fstat(fileno(f), &st)) { warn(path); if (f) fclose(f); return; }
    size_t len = (size_t)st.st_size;
    unsigned char *d = xrealloc(NULL, len + 1);
    if (fread(d, 1, len, f) != len) { warn(path); fclose(f); free(d); return; }
    fclose(f);
    Elf64_Ehdr e;
    if (len < sizeof e || memcmp(d, ELFMAG, 4) || d[EI_CLASS] != ELFCLASS64) { fprintf(stderr, "strip: %s: file format not recognized\n", path); status = 1; free(d); return; }
    memcpy(&e, d, sizeof e);
    if (e.e_type != ET_EXEC && e.e_type != ET_DYN) { fprintf(stderr, "strip: %s: relocatable objects are not supported\n", path); status = 1; free(d); return; }
    if (!e.e_shnum || e.e_shoff + (size_t)e.e_shnum * sizeof(Elf64_Shdr) > len || e.e_shstrndx >= e.e_shnum) { free(d); return; }
    Elf64_Shdr *sh = xrealloc(NULL, (size_t)e.e_shnum * sizeof *sh), *out = xrealloc(NULL, (size_t)e.e_shnum * sizeof *out);
    memcpy(sh, d + e.e_shoff, (size_t)e.e_shnum * sizeof *sh);
    const char *names = (const char *)d + sh[e.e_shstrndx].sh_offset;
    /* everything the loader needs lies below the last allocated byte */
    size_t end = e.e_phoff + (size_t)e.e_phnum * sizeof(Elf64_Phdr);
    for (int i = 0; i < e.e_phnum; i++) { Elf64_Phdr p; memcpy(&p, d + e.e_phoff + (size_t)i * sizeof p, sizeof p); if (p.p_offset + p.p_filesz > end) end = p.p_offset + p.p_filesz; }
    int *map = xrealloc(NULL, (size_t)e.e_shnum * sizeof *map);
    int n = 0;
    for (int i = 0; i < e.e_shnum; i++) {
        const char *name = names + sh[i].sh_name;
        int keep = i == 0 || (sh[i].sh_flags & SHF_ALLOC) || i == e.e_shstrndx ||
                   (sh[i].sh_type != SHT_SYMTAB && strcmp(name, ".strtab") && strncmp(name, ".debug", 6) && strncmp(name, ".zdebug", 7) && strcmp(name, ".stab") && strcmp(name, ".stabstr"));
        map[i] = keep ? n : 0;
        if (keep) out[n++] = sh[i];
    }
    if (n == e.e_shnum) goto done;
    unsigned char *result = calloc(len + (size_t)n * sizeof *out + 64, 1);
    memcpy(result, d, end);
    size_t at = end;
    for (int i = 1; i < n; i++) {
        if ((out[i].sh_flags & SHF_ALLOC) || (out[i].sh_offset + out[i].sh_size <= end)) continue;
        size_t align = out[i].sh_addralign ? out[i].sh_addralign : 1;
        at = (at + align - 1) / align * align;
        if (out[i].sh_type != SHT_NOBITS) { memcpy(result + at, d + out[i].sh_offset, out[i].sh_size); out[i].sh_offset = at; at += out[i].sh_size; }
    }
    for (int i = 1; i < n; i++) {
        if (out[i].sh_link < e.e_shnum) out[i].sh_link = (Elf64_Word)map[out[i].sh_link];
        if ((out[i].sh_flags & SHF_INFO_LINK) && out[i].sh_info < e.e_shnum) out[i].sh_info = (Elf64_Word)map[out[i].sh_info];
    }
    at = (at + 7) / 8 * 8;
    e.e_shoff = at; e.e_shnum = (Elf64_Half)n; e.e_shstrndx = (Elf64_Half)map[e.e_shstrndx];
    memcpy(result + at, out, (size_t)n * sizeof *out);
    at += (size_t)n * sizeof *out;
    memcpy(result, &e, sizeof e);
    /* replace the file atomically */
    char tmp[PATH_MAX];
    snprintf(tmp, sizeof tmp, "%s.XXXXXX", path);
    int fd = mkstemp(tmp);
    if (fd < 0 || write(fd, result, at) != (ssize_t)at || fchmod(fd, st.st_mode & 07777) || close(fd) || rename(tmp, path)) { warn(path); unlink(tmp); }
    free(result);
done:
    free(d); free(sh); free(out); free(map);
}
int main(int argc, char **argv) {
    prog = "strip";
    if (argc < 2) die(1, "usage: strip file...");
    for (int i = 1; i < argc; i++) strip(argv[i]);
    return status;
}
