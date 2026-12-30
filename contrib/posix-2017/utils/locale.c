/* locale: report the locale environment, or list the available locales and charmaps. */
#include "common.h"
#include <langinfo.h>
static const char *const cats[] = {"LC_CTYPE", "LC_NUMERIC", "LC_TIME", "LC_COLLATE", "LC_MONETARY", "LC_MESSAGES"};
static const struct { const char *name; nl_item item; } keys[] = {
    {"charmap", CODESET}, {"d_t_fmt", D_T_FMT}, {"d_fmt", D_FMT}, {"t_fmt", T_FMT}, {"t_fmt_ampm", T_FMT_AMPM}, {"am_pm", AM_STR},
    {"yesexpr", YESEXPR}, {"noexpr", NOEXPR}, {"decimal_point", RADIXCHAR}, {"thousands_sep", THOUSEP}, {"currency_symbol", CRNCYSTR}};
int main(int argc, char **argv) {
    prog = "locale";
    setlocale(LC_ALL, "");
    int all = 0, maps = 0, show_cat = 0, show_key = 0, c;
    while ((c = getopt(argc, argv, "amck")) != -1) { if (c == 'a') all = 1; else if (c == 'm') maps = 1; else if (c == 'c') show_cat = 1; else if (c == 'k') show_key = 1; else return 1; }
    if (all) {
        puts("C\nPOSIX");
        DIR *d = opendir("/usr/lib/locale");
        struct dirent *e;
        while (d && (e = readdir(d))) if (e->d_name[0] != '.' && strcmp(e->d_name, "locale-archive")) puts(e->d_name);
        if (d) closedir(d);
        return finish();
    }
    if (maps) { puts("ANSI_X3.4-1968\nUTF-8"); return finish(); }
    if (optind == argc) {
        const char *lang = getenv("LANG"), *lc_all = getenv("LC_ALL");
        printf("LANG=%s\n", lang ? lang : "");
        for (int i = 0; i < 6; i++) {
            const char *own = getenv(cats[i]);
            if (lc_all && *lc_all) printf("%s=\"%s\"\n", cats[i], lc_all);
            else if (own && *own) printf("%s=%s\n", cats[i], own);
            else printf("%s=\"%s\"\n", cats[i], lang && *lang ? lang : "POSIX");
        }
        printf("LC_ALL=%s\n", lc_all ? lc_all : "");
        return finish();
    }
    for (int i = optind; i < argc; i++) {
        size_t k = 0; while (k < sizeof keys / sizeof *keys && strcmp(argv[i], keys[k].name)) k++;
        if (k == sizeof keys / sizeof *keys) { fprintf(stderr, "locale: unknown keyword: %s\n", argv[i]); status = 1; continue; }
        if (show_cat) puts(k == 0 ? "LC_CTYPE" : k < 6 ? "LC_TIME" : k < 8 ? "LC_MESSAGES" : k < 10 ? "LC_NUMERIC" : "LC_MONETARY");
        if (show_key) printf("%s=\"%s\"\n", keys[k].name, nl_langinfo(keys[k].item)); else puts(nl_langinfo(keys[k].item));
    }
    return finish();
}
