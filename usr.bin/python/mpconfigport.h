/* python : reglages de MicroPython pour POSIX-NOYAU */
#include <stdint.h>
#include <stddef.h>

#define MICROPY_CONFIG_ROM_LEVEL          (MICROPY_CONFIG_ROM_LEVEL_EXTRA_FEATURES)
#define MICROPY_ENABLE_COMPILER           (1)
#define MICROPY_ENABLE_GC                 (1)
#define MICROPY_FLOAT_IMPL                (MICROPY_FLOAT_IMPL_DOUBLE)
#define MICROPY_LONGINT_IMPL              (MICROPY_LONGINT_IMPL_MPZ)
#define MICROPY_ENABLE_SOURCE_LINE        (1)
#define MICROPY_ERROR_REPORTING           (MICROPY_ERROR_REPORTING_DETAILED)
#define MICROPY_HELPER_REPL               (1)
#define MICROPY_REPL_AUTO_INDENT          (1)
#define MICROPY_ENABLE_EXTERNAL_IMPORT    (1)
#define MICROPY_KBD_EXCEPTION             (1)
#define MICROPY_VFS                       (1)
#define MICROPY_VFS_POSIX                 (1)
#define MICROPY_READER_VFS                (1)
#define MICROPY_PY_SYS_PLATFORM           "posix-noyau"
#define MICROPY_PY_SYS_EXIT               (1)
#define MICROPY_PY_SYS_PATH               (1)
#define MICROPY_PY_SYS_ARGV               (1)
/* les modules de extmod/ qui demandent du materiel sont coupes */
#define MICROPY_PY_ASYNCIO                (0)
#define MICROPY_PY_SELECT                 (0)

typedef intptr_t mp_off_t;
#define MICROPY_HW_BOARD_NAME "POSIX-NOYAU"
#define MICROPY_HW_MCU_NAME "x86_64"
#define MP_STATE_PORT MP_STATE_VM
#define alloca(n) __builtin_alloca(n)
#define MICROPY_FLOAT_USE_NATIVE_FLT16 (0)
