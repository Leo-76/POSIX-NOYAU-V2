#ifndef PX_STDIO_TYPES_H
#define PX_STDIO_TYPES_H

/* px_FILE is distinct from the libc's FILE: use it only with px_ functions. */
typedef struct px_file px_FILE;
extern px_FILE *const px_stdin, *const px_stdout, *const px_stderr;

#endif
