/* Collects the variadic arguments of execl* into an array on the stack. */
#ifndef PX_EXECARGS_H
#define PX_EXECARGS_H

#include <stdarg.h>
#include <stddef.h>

#define PX_COLLECT(arg0, ap, argv, after)                         \
    size_t n = 1;                                                 \
    va_start(ap, arg0);                                           \
    if (arg0 != NULL)                                             \
        while (va_arg(ap, char *) != NULL)                        \
            n++;                                                  \
    va_end(ap);                                                   \
    char *argv[n + 1];                                            \
    argv[0] = (char *)arg0;                                       \
    va_start(ap, arg0);                                           \
    for (size_t i = 1; argv[i - 1] != NULL; i++)                  \
        argv[i] = va_arg(ap, char *);                             \
    after;                                                        \
    va_end(ap)

#endif
