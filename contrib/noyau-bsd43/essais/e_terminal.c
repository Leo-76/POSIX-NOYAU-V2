#include "essai.h"
#include "terminal.h"
static void tape(struct terminal *t, const char *s) { while (*s) term_frappe(t, *s++); }
int main(void)
{
    static struct terminal t; char b[64];
    term_init(&t);
    tape(&t, "lx\177s -l");
    VERIFIE(term_lit(&t, b, 64) == -1);
    tape(&t, "\r");
    VERIFIE(term_lit(&t, b, 64) == 6 && !memcmp(b, "ls -l\n", 6));
    tape(&t, "un deux\027trois\n");
    VERIFIE(term_lit(&t, b, 3) == 3 && term_lit(&t, b, 64) == 6 && !memcmp(b, "trois\n", 6));
    tape(&t, "oubli\025ok\n\004");
    VERIFIE(term_lit(&t, b, 64) == 3 && term_lit(&t, b, 64) == 0 && term_lit(&t, b, 64) == -1);
    tape(&t, "abc\003");
    VERIFIE(t.signal == S_INT && term_lit(&t, b, 64) == -1);
    tape(&t, "\023"); VERIFIE(t.arrete); tape(&t, "\021"); VERIFIE(!t.arrete);
    t.mode = T_BRUT; t.ns = 0; t.signal = 0;
    tape(&t, "a\003");
    VERIFIE(term_lit(&t, b, 64) == 2 && b[1] == 3 && !t.signal && !t.ns);
    return bilan("terminal");
}
