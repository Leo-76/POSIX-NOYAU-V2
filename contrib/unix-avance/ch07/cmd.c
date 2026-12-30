/* Fig 7.9 and 7.11: recover from a deeply nested error with longjmp */
#include "apue.h"
#include <setjmp.h>
#define TOK_ADD 5
static jmp_buf jmpbuffer;
static char *ptr;

static int get_token(void)
{
    char *word = strtok(ptr, " \t\n");
    ptr = NULL;
    if (word == NULL)
        return 0;
    return strcmp(word, "add") == 0 ? TOK_ADD : -atoi(word) - 100;
}
static void cmd_add(void)
{
    int tok, sum = 0;
    while ((tok = get_token()) != 0) {
        if (tok > -100)
            longjmp(jmpbuffer, 1);
        sum += -tok - 100;
    }
    printf("%d\n", sum);
}
static void do_line(char *line)
{
    ptr = line;
    for (int cmd; (cmd = get_token()) != 0; ) {
        if (cmd != TOK_ADD)
            longjmp(jmpbuffer, 1);
        cmd_add();
    }
}
int main(void)
{
    char line[MAXLINE];
    if (setjmp(jmpbuffer) != 0)
        puts("error");
    while (fgets(line, MAXLINE, stdin) != NULL)
        do_line(line);
    return 0;
}
