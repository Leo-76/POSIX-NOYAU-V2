/* <stdio.h>; every function is prefixed with px_. */
#ifndef PX_STDIO_H
#define PX_STDIO_H

#include <px_stdio_types.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <sys/types.h>
#include <wchar.h>

int px_asprintf(char **restrict out, const char *restrict fmt, ...);
void px_clearerr(px_FILE *f);
char *px_ctermid(char *s);
int px_dprintf(int fd, const char *restrict fmt, ...);
int px_fclose(px_FILE *f);
px_FILE *px_fdopen(int fd, const char *mode);
int px_feof(px_FILE *f);
int px_ferror(px_FILE *f);
int px_fflush(px_FILE *f);
int px_fgetc(px_FILE *f);
int px_fgetpos(px_FILE *restrict f, off_t *restrict pos);
char *px_fgets(char *restrict s, int n, px_FILE *restrict f);
int px_fileno(px_FILE *f);
void px_flockfile(px_FILE *f);
px_FILE *px_fmemopen(void *restrict buf, size_t size, const char *restrict mode);
px_FILE *px_fopen(const char *restrict path, const char *restrict mode);
int px_fprintf(px_FILE *restrict f, const char *restrict fmt, ...);
int px_fputc(int c, px_FILE *f);
int px_fputs(const char *restrict s, px_FILE *restrict f);
size_t px_fread(void *restrict data, size_t size, size_t n, px_FILE *restrict f);
px_FILE *px_freopen(const char *restrict path, const char *restrict mode, px_FILE *restrict f);
int px_fscanf(px_FILE *restrict f, const char *restrict fmt, ...);
int px_fseek(px_FILE *f, long off, int whence);
int px_fseeko(px_FILE *f, off_t off, int whence);
int px_fsetpos(px_FILE *f, const off_t *pos);
long px_ftell(px_FILE *f);
off_t px_ftello(px_FILE *f);
int px_ftrylockfile(px_FILE *f);
void px_funlockfile(px_FILE *f);
size_t px_fwrite(const void *restrict data, size_t size, size_t n, px_FILE *restrict f);
int px_getc(px_FILE *f);
int px_getc_unlocked(px_FILE *f);
int px_getchar(void);
int px_getchar_unlocked(void);
ssize_t px_getdelim(char **restrict line, size_t *restrict cap, int delim, px_FILE *restrict f);
ssize_t px_getline(char **restrict line, size_t *restrict cap, px_FILE *restrict f);
px_FILE *px_open_memstream(char **out, size_t *size);
int px_pclose(px_FILE *f);
void px_perror(const char *s);
px_FILE *px_popen(const char *command, const char *mode);
int px_printf(const char *restrict fmt, ...);
int px_putc(int c, px_FILE *f);
int px_putc_unlocked(int c, px_FILE *f);
int px_putchar(int c);
int px_putchar_unlocked(int c);
int px_puts(const char *s);
int px_remove(const char *path);
int px_rename(const char *from, const char *to);
int px_renameat(int fd1, const char *from, int fd2, const char *to);
void px_rewind(px_FILE *f);
int px_scanf(const char *restrict fmt, ...);
void px_setbuf(px_FILE *restrict f, char *restrict buf);
int px_setvbuf(px_FILE *restrict f, char *restrict buf, int type, size_t size);
int px_snprintf(char *restrict s, size_t size, const char *restrict fmt, ...);
int px_sprintf(char *restrict s, const char *restrict fmt, ...);
int px_sscanf(const char *restrict s, const char *restrict fmt, ...);
px_FILE *px_tmpfile(void);
char *px_tmpnam(char *s);
int px_ungetc(int c, px_FILE *f);
int px_vasprintf(char **restrict out, const char *restrict fmt, va_list ap);
int px_vdprintf(int fd, const char *restrict fmt, va_list ap);
int px_vfprintf(px_FILE *restrict f, const char *restrict fmt, va_list ap);
int px_vfscanf(px_FILE *restrict f, const char *restrict fmt, va_list ap);
int px_vprintf(const char *restrict fmt, va_list ap);
int px_vscanf(const char *restrict fmt, va_list ap);
int px_vsnprintf(char *restrict s, size_t size, const char *restrict fmt, va_list ap);
int px_vsprintf(char *restrict s, const char *restrict fmt, va_list ap);
int px_vsscanf(const char *restrict s, const char *restrict fmt, va_list ap);

int px_fwide(px_FILE *f, int mode);
wint_t px_fgetwc(px_FILE *f);
wint_t px_getwc(px_FILE *f);
wint_t px_getwchar(void);
wint_t px_fputwc(wchar_t wc, px_FILE *f);
wint_t px_putwc(wchar_t wc, px_FILE *f);
wint_t px_putwchar(wchar_t wc);
wint_t px_ungetwc(wint_t wc, px_FILE *f);
wchar_t *px_fgetws(wchar_t *restrict s, int n, px_FILE *restrict f);
int px_fputws(const wchar_t *restrict s, px_FILE *restrict f);
int px_vfwprintf(px_FILE *restrict f, const wchar_t *restrict format, va_list ap);
int px_vswprintf(wchar_t *restrict s, size_t n, const wchar_t *restrict format, va_list ap);
int px_vfwscanf(px_FILE *restrict f, const wchar_t *restrict format, va_list ap);
int px_vswscanf(const wchar_t *restrict s, const wchar_t *restrict format, va_list ap);
int px_vwprintf(const wchar_t *restrict format, va_list ap);
int px_vwscanf(const wchar_t *restrict format, va_list ap);
int px_wprintf(const wchar_t *restrict format, ...);
int px_fwprintf(px_FILE *restrict f, const wchar_t *restrict format, ...);
int px_swprintf(wchar_t *restrict s, size_t n, const wchar_t *restrict format, ...);
int px_wscanf(const wchar_t *restrict format, ...);
int px_fwscanf(px_FILE *restrict f, const wchar_t *restrict format, ...);
int px_swscanf(const wchar_t *restrict s, const wchar_t *restrict format, ...);
px_FILE *px_open_wmemstream(wchar_t **out, size_t *size);

#endif
