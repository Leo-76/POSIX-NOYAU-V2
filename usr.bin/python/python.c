/* python [-c commande | script [arguments...]] ; sans rien, la boucle interactive */
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

#include "py/builtin.h"
#include "py/compile.h"
#include "py/gc.h"
#include "py/mperrno.h"
#include "py/mphal.h"
#include "py/runtime.h"
#include "py/stackctrl.h"
#include "extmod/vfs.h"
#include "extmod/vfs_posix.h"
#include "shared/runtime/gchelper.h"
#include "shared/runtime/pyexec.h"

#define TAS (8 * 1024 * 1024)

int mp_hal_stdin_rx_chr(void)
{
    unsigned char c;
    fflush(stdout);
    if (read(0, &c, 1) != 1)
        return 4;                       /* fin de l'entree : Ctrl-D */
    return c;
}

mp_uint_t mp_hal_stdout_tx_strn(const char *s, size_t n)
{
    size_t r = fwrite(s, 1, n, stdout);
    fflush(stdout);
    return r;
}

mp_uint_t mp_hal_ticks_ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

mp_uint_t mp_hal_ticks_us(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000000 + t.tv_nsec / 1000;
}

mp_uint_t mp_hal_ticks_cpu(void) { return mp_hal_ticks_us(); }

uint64_t mp_hal_time_ns(void)
{
    struct timespec t;
    clock_gettime(CLOCK_REALTIME, &t);
    return (uint64_t)t.tv_sec * 1000000000u + t.tv_nsec;
}

void mp_hal_delay_us(mp_uint_t us)
{
    struct timespec t = { us / 1000000, (us % 1000000) * 1000 };
    nanosleep(&t, NULL);
    mp_handle_pending(true);
}

void mp_hal_delay_ms(mp_uint_t ms) { mp_hal_delay_us(ms * 1000); }

void gc_collect(void)
{
    gc_collect_start();
    gc_helper_collect_regs_and_stack();
    gc_collect_end();
}

void nlr_jump_fail(void *v)
{
    (void)v;
    fprintf(stderr, "python: erreur fatale\n");
    exit(1);
}

void MP_NORETURN __fatal_error(const char *m)
{
    fprintf(stderr, "python: %s\n", m);
    exit(1);
}

static void interrompt(int s)
{
    (void)s;
    mp_sched_keyboard_interrupt();
}

static void monte_racine(void)
{
    mp_obj_t args[2] = {
        MP_OBJ_TYPE_GET_SLOT(&mp_type_vfs_posix, make_new)(&mp_type_vfs_posix, 0, 0, NULL),
        MP_OBJ_NEW_QSTR(MP_QSTR__slash_),
    };
    mp_vfs_mount(2, args, (mp_map_t *)&mp_const_empty_map);
    /* les chemins relatifs partent du repertoire courant du shell */
    char d[512];
    MP_STATE_VM(vfs_cur) = MP_STATE_VM(vfs_mount_table);
    if (getcwd(d, sizeof d))
        mp_vfs_chdir(mp_obj_new_str(d, strlen(d)));
}

/* 0, ou le code de sys.exit, ou 1 apres une exception */
static int execute(mp_lexer_t *(*ouvre)(const char *), const char *quoi)
{
    nlr_buf_t nlr;
    if (nlr_push(&nlr) == 0) {
        mp_lexer_t *lex = ouvre(quoi);
        qstr nom = lex->source_name;
        mp_parse_tree_t arbre = mp_parse(lex, MP_PARSE_FILE_INPUT);
        mp_call_function_0(mp_compile(&arbre, nom, false));
        mp_handle_pending(true);
        nlr_pop();
        return 0;
    }
    mp_obj_t e = MP_OBJ_FROM_PTR(nlr.ret_val);
    if (mp_obj_is_subclass_fast(MP_OBJ_FROM_PTR(mp_obj_get_type(e)), MP_OBJ_FROM_PTR(&mp_type_SystemExit))) {
        mp_obj_t v = mp_obj_exception_get_value(e);
        mp_int_t n = 0;
        if (v == mp_const_none)
            return 0;
        if (mp_obj_get_int_maybe(v, &n))
            return n & 255;
        fflush(stdout);
        mp_obj_print_helper(&mp_plat_print, v, PRINT_STR);
        mp_hal_stdout_tx_strn("\n", 1);
        return 1;
    }
    fflush(stdout);
    mp_obj_print_exception(&mp_plat_print, e);
    return 1;
}

static mp_lexer_t *depuis_texte(const char *s)
{
    return mp_lexer_new_from_str_len(MP_QSTR__lt_stdin_gt_, s, strlen(s), 0);
}

static mp_lexer_t *depuis_fichier(const char *s)
{
    return mp_lexer_new_from_file(qstr_from_str(s));
}

int main(int argc, char **argv)
{
    int repere, code = 0;
    mp_stack_set_top(&repere);
    mp_stack_set_limit(48 * 1024);
    void *tas = malloc(TAS);
    if (!tas) {
        fprintf(stderr, "python: pas assez de memoire\n");
        return 1;
    }
    gc_init(tas, (char *)tas + TAS);
    mp_init();
    monte_racine();
    signal(SIGINT, interrompt);

    int premier = argc > 2 && !strcmp(argv[1], "-c") ? 3 : 1;
    if (premier == 3)
        mp_obj_list_append(mp_sys_argv, MP_OBJ_NEW_QSTR(qstr_from_str("-c")));
    for (int i = premier; i < argc; i++)
        mp_obj_list_append(mp_sys_argv, mp_obj_new_str(argv[i], strlen(argv[i])));

    if (premier == 3) {
        code = execute(depuis_texte, argv[2]);
    } else if (argc > 1) {
        /* import cherche d'abord a cote du script */
        char *fin = strrchr(argv[1], '/');
        if (fin)
            mp_obj_list_store(mp_sys_path, MP_OBJ_NEW_SMALL_INT(0),
                mp_obj_new_str(argv[1], fin == argv[1] ? 1 : fin - argv[1]));
        code = execute(depuis_fichier, argv[1]);
    } else {
        struct termios avant, brut;
        int terminal = tcgetattr(0, &avant) == 0;
        if (terminal) {
            brut = avant;
            brut.c_lflag &= ~(ICANON | ECHO | ISIG);
            brut.c_iflag &= ~(ICRNL | IXON);
            brut.c_cc[VMIN] = 1;
            brut.c_cc[VTIME] = 0;
            tcsetattr(0, TCSANOW, &brut);
        }
        pyexec_friendly_repl();
        if (terminal)
            tcsetattr(0, TCSANOW, &avant);
    }
    mp_deinit();
    fflush(stdout);
    return code;
}
