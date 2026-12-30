/* <regex.h>; px_regex_t replaces regex_t. */
#ifndef PX_REGEX_H
#define PX_REGEX_H

#include <regex.h>
#include <stddef.h>

typedef struct {
    size_t re_nsub;
    void *re_program;
} px_regex_t;

int px_regcomp(px_regex_t *restrict preg, const char *restrict pattern, int cflags);
int px_regexec(const px_regex_t *restrict preg, const char *restrict string, size_t nmatch,
               regmatch_t pmatch[restrict], int eflags);
size_t px_regerror(int errcode, const px_regex_t *restrict preg, char *restrict buf, size_t size);
void px_regfree(px_regex_t *preg);

#endif
