/* Subset of <string.h>; every function is prefixed with px_. */
#ifndef PX_STRING_H
#define PX_STRING_H

#include <stddef.h>
#include <locale.h>

void *px_memccpy(void *restrict dst, const void *restrict src, int c, size_t n);
void *px_memchr(const void *s, int c, size_t n);
int px_memcmp(const void *a, const void *b, size_t n);
void *px_memcpy(void *restrict dst, const void *restrict src, size_t n);
void *px_memmem(const void *hay, size_t haylen, const void *needle, size_t len);
void *px_memmove(void *dst, const void *src, size_t n);
void *px_memset(void *s, int c, size_t n);
char *px_stpcpy(char *restrict dst, const char *restrict src);
char *px_stpncpy(char *restrict dst, const char *restrict src, size_t n);
char *px_strcat(char *restrict dst, const char *restrict src);
char *px_strchr(const char *s, int c);
int px_strcmp(const char *a, const char *b);
int px_strcoll(const char *a, const char *b);
int px_strcoll_l(const char *a, const char *b, locale_t loc);
char *px_strcpy(char *restrict dst, const char *restrict src);
size_t px_strcspn(const char *s, const char *reject);
char *px_strdup(const char *s);
int px_strerror_r(int err, char *buf, size_t size);
char *px_strerror(int err);
char *px_strerror_l(int err, locale_t loc);
size_t px_strlcat(char *restrict dst, const char *restrict src, size_t size);
size_t px_strlcpy(char *restrict dst, const char *restrict src, size_t size);
size_t px_strlen(const char *s);
char *px_strncat(char *restrict dst, const char *restrict src, size_t n);
int px_strncmp(const char *a, const char *b, size_t n);
char *px_strncpy(char *restrict dst, const char *restrict src, size_t n);
char *px_strndup(const char *s, size_t n);
size_t px_strnlen(const char *s, size_t max);
char *px_strpbrk(const char *s, const char *accept);
char *px_strrchr(const char *s, int c);
char *px_strsignal(int sig);
size_t px_strspn(const char *s, const char *accept);
char *px_strstr(const char *hay, const char *needle);
char *px_strtok(char *restrict s, const char *restrict sep);
char *px_strtok_r(char *restrict s, const char *restrict sep, char **restrict state);
size_t px_strxfrm(char *restrict dst, const char *restrict src, size_t n);
size_t px_strxfrm_l(char *restrict dst, const char *restrict src, size_t n, locale_t loc);

#endif
