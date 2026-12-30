/* stty: print or change terminal settings. */
#include "common.h"
#include <sys/ioctl.h>
#include <termios.h>
typedef struct { const char *name; int field; tcflag_t mask, value; } Flag;
enum { I, O, C, L };
#define F(n, f, m) {n, f, m, m}
static const Flag flags[] = {
    F("parenb", C, PARENB), F("parodd", C, PARODD), F("hupcl", C, HUPCL), F("hup", C, HUPCL), F("cstopb", C, CSTOPB), F("cread", C, CREAD), F("clocal", C, CLOCAL),
    {"cs5", C, CSIZE, CS5}, {"cs6", C, CSIZE, CS6}, {"cs7", C, CSIZE, CS7}, {"cs8", C, CSIZE, CS8},
    F("ignbrk", I, IGNBRK), F("brkint", I, BRKINT), F("ignpar", I, IGNPAR), F("parmrk", I, PARMRK), F("inpck", I, INPCK), F("istrip", I, ISTRIP), F("inlcr", I, INLCR),
    F("igncr", I, IGNCR), F("icrnl", I, ICRNL), F("ixon", I, IXON), F("ixany", I, IXANY), F("ixoff", I, IXOFF),
    F("opost", O, OPOST), F("onlcr", O, ONLCR), F("ocrnl", O, OCRNL), F("onocr", O, ONOCR), F("onlret", O, ONLRET), F("ofill", O, OFILL), F("ofdel", O, OFDEL),
    {"cr0", O, CRDLY, CR0}, {"cr1", O, CRDLY, CR1}, {"cr2", O, CRDLY, CR2}, {"cr3", O, CRDLY, CR3}, {"nl0", O, NLDLY, NL0}, {"nl1", O, NLDLY, NL1},
    {"tab0", O, TABDLY, TAB0}, {"tab1", O, TABDLY, TAB1}, {"tab2", O, TABDLY, TAB2}, {"tab3", O, TABDLY, TAB3}, {"bs0", O, BSDLY, BS0}, {"bs1", O, BSDLY, BS1},
    {"ff0", O, FFDLY, FF0}, {"ff1", O, FFDLY, FF1}, {"vt0", O, VTDLY, VT0}, {"vt1", O, VTDLY, VT1},
    F("isig", L, ISIG), F("icanon", L, ICANON), F("iexten", L, IEXTEN), F("echo", L, ECHO), F("echoe", L, ECHOE), F("echok", L, ECHOK), F("echonl", L, ECHONL),
    F("noflsh", L, NOFLSH), F("tostop", L, TOSTOP)};
#define NFLAGS (int)(sizeof flags / sizeof *flags)
static const struct { const char *name; int i; } chars[] = {{"eof", VEOF}, {"eol", VEOL}, {"erase", VERASE}, {"intr", VINTR}, {"kill", VKILL}, {"quit", VQUIT}, {"susp", VSUSP}, {"start", VSTART}, {"stop", VSTOP}};
static const struct { speed_t code; long baud; } speeds[] = {{B0,0},{B50,50},{B75,75},{B110,110},{B134,134},{B150,150},{B200,200},{B300,300},{B600,600},{B1200,1200},{B1800,1800},{B2400,2400},{B4800,4800},{B9600,9600},{B19200,19200},{B38400,38400},{B57600,57600},{B115200,115200},{B230400,230400}};
static tcflag_t *word(struct termios *t, int f) { return f == I ? &t->c_iflag : f == O ? &t->c_oflag : f == C ? &t->c_cflag : &t->c_lflag; }
static long baud(speed_t s) { for (size_t i = 0; i < sizeof speeds / sizeof *speeds; i++) if (speeds[i].code == s) return speeds[i].baud; return -1; }
static void show_char(const char *name, cc_t c) {
    if (c == _POSIX_VDISABLE) printf("%s = <undef>; ", name);
    else if (c < 32) printf("%s = ^%c; ", name, c + 64);
    else if (c == 127) printf("%s = ^?; ", name);
    else printf("%s = %c; ", name, c);
}
static void show(struct termios *t, int all) {
    struct winsize w = {0, 0, 0, 0};
    ioctl(0, TIOCGWINSZ, &w);
    printf("speed %ld baud;", baud(cfgetospeed(t)));
    if (all) printf(" rows %d; columns %d;", w.ws_row, w.ws_col);
    putchar('\n');
    for (size_t i = 0; i < sizeof chars / sizeof *chars; i++) show_char(chars[i].name, t->c_cc[chars[i].i]);
    printf("min = %d; time = %d;\n", t->c_cc[VMIN], t->c_cc[VTIME]);
    int col = 0;
    for (int i = 0; i < NFLAGS; i++) {
        const Flag *f = &flags[i];
        if (!strcmp(f->name, "hup")) continue;
        int on = (*word(t, f->field) & f->mask) == f->value;
        int multi = f->mask != f->value;
        if (multi && !on) continue;
        if (!all && f->field != C && f->field != L && !on) continue;
        col += printf("%s%s ", on ? "" : "-", f->name);
        if (col > 70) putchar('\n'), col = 0;
    }
    if (col) putchar('\n');
}
static cc_t control(const char *s) {
    if (!strcmp(s, "^-") || !strcmp(s, "undef")) return _POSIX_VDISABLE;
    if (s[0] == '^' && s[1]) return s[1] == '?' ? 127 : (cc_t)(s[1] & 31);
    return (cc_t)s[0];
}
int main(int argc, char **argv) {
    prog = "stty";
    struct termios t;
    if (tcgetattr(0, &t)) die(1, "standard input: %s", strerror(errno));
    if (argc == 1 || !strcmp(argv[1], "-a")) { show(&t, argc > 1); return finish(); }
    if (!strcmp(argv[1], "-g")) {
        printf("%lx:%lx:%lx:%lx:%lx:%lx", (unsigned long)t.c_iflag, (unsigned long)t.c_oflag, (unsigned long)t.c_cflag, (unsigned long)t.c_lflag, (unsigned long)cfgetispeed(&t), (unsigned long)cfgetospeed(&t));
        for (int i = 0; i < NCCS; i++) printf(":%x", t.c_cc[i]);
        putchar('\n');
        return finish();
    }
    struct winsize w;
    int resize = 0;
    ioctl(0, TIOCGWINSZ, &w);
    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        unsigned long v[6];
        int used;
        if (sscanf(a, "%lx:%lx:%lx:%lx:%lx:%lx%n", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &used) == 6) {   /* output of -g */
            t.c_iflag = (tcflag_t)v[0]; t.c_oflag = (tcflag_t)v[1]; t.c_cflag = (tcflag_t)v[2]; t.c_lflag = (tcflag_t)v[3];
            cfsetispeed(&t, (speed_t)v[4]); cfsetospeed(&t, (speed_t)v[5]);
            const char *p = a + used; unsigned long c; int n;
            for (int k = 0; k < NCCS && sscanf(p, ":%lx%n", &c, &n) == 1; k++) t.c_cc[k] = (cc_t)c, p += n;
            continue;
        }
        int off = *a == '-', found = 0;
        const char *name = a + off;
        for (int k = 0; k < NFLAGS && !found; k++) if (!strcmp(name, flags[k].name)) {
            tcflag_t *f = word(&t, flags[k].field);
            if (off) *f &= ~flags[k].mask; else *f = (*f & ~flags[k].mask) | flags[k].value;
            found = 1;
        }
        if (found) continue;
        for (size_t k = 0; k < sizeof chars / sizeof *chars; k++) if (!strcmp(a, chars[k].name) && i + 1 < argc) { t.c_cc[chars[k].i] = control(argv[++i]); found = 1; break; }
        if (found) continue;
        if ((!strcmp(a, "min") || !strcmp(a, "time")) && i + 1 < argc) { t.c_cc[*a == 'm' ? VMIN : VTIME] = (cc_t)number(argv[++i], a); continue; }
        if ((!strcmp(a, "ispeed") || !strcmp(a, "ospeed")) && i + 1 < argc) a = argv[++i];
        if (isdigit((unsigned char)*a)) {
            long b = number(a, "speed");
            size_t k = 0; while (k < sizeof speeds / sizeof *speeds && speeds[k].baud != b) k++;
            if (k == sizeof speeds / sizeof *speeds) die(1, "unsupported speed: %s", a);
            int which = i > 1 && !strcmp(argv[i - 1], "ispeed") ? 1 : i > 1 && !strcmp(argv[i - 1], "ospeed") ? 2 : 3;
            if (which & 1) cfsetispeed(&t, speeds[k].code);
            if (which & 2) cfsetospeed(&t, speeds[k].code);
        } else if (!strcmp(a, "evenp") || !strcmp(a, "parity")) t.c_cflag = (t.c_cflag & ~(tcflag_t)(CSIZE | PARODD)) | CS7 | PARENB;
        else if (!strcmp(a, "oddp")) t.c_cflag = (t.c_cflag & ~(tcflag_t)CSIZE) | CS7 | PARENB | PARODD;
        else if (!strcmp(a, "-evenp") || !strcmp(a, "-parity") || !strcmp(a, "-oddp")) t.c_cflag = (t.c_cflag & ~(tcflag_t)(CSIZE | PARENB)) | CS8;
        else if (!strcmp(a, "raw")) t.c_lflag &= ~(tcflag_t)(ICANON | ISIG | IEXTEN), t.c_iflag &= ~(tcflag_t)(IXON | ICRNL), t.c_oflag &= ~(tcflag_t)OPOST, t.c_cc[VMIN] = 1, t.c_cc[VTIME] = 0;
        else if (!strcmp(a, "cooked") || !strcmp(a, "-raw") || !strcmp(a, "sane")) t.c_lflag |= ICANON | ISIG | IEXTEN | ECHO | ECHOE | ECHOK, t.c_iflag |= IXON | ICRNL | BRKINT, t.c_oflag |= OPOST | ONLCR;
        else if (!strcmp(a, "nl")) t.c_iflag &= ~(tcflag_t)ICRNL, t.c_oflag &= ~(tcflag_t)ONLCR;
        else if (!strcmp(a, "-nl")) t.c_iflag = (t.c_iflag | ICRNL) & ~(tcflag_t)(INLCR | IGNCR), t.c_oflag = (t.c_oflag | ONLCR) & ~(tcflag_t)(OCRNL | ONLRET);
        else if (!strcmp(a, "ek")) t.c_cc[VERASE] = 127, t.c_cc[VKILL] = 21;
        else if (!strcmp(a, "tabs")) t.c_oflag &= ~(tcflag_t)TABDLY;
        else if (!strcmp(a, "-tabs")) t.c_oflag |= TAB3;
        else if (!strcmp(a, "rows") && i + 1 < argc) w.ws_row = (unsigned short)number(argv[++i], a), resize = 1;
        else if ((!strcmp(a, "cols") || !strcmp(a, "columns")) && i + 1 < argc) w.ws_col = (unsigned short)number(argv[++i], a), resize = 1;
        else die(1, "invalid argument: %s", a);
    }
    if (tcsetattr(0, TCSADRAIN, &t)) die(1, "%s", strerror(errno));
    if (resize) ioctl(0, TIOCSWINSZ, &w);
    return 0;
}
