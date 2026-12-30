#ifndef PX_PROGRAM_H
#define PX_PROGRAM_H

#include <stddef.h>

enum px_op { RX_SET, RX_BOL, RX_EOL, RX_SPLIT, RX_JMP, RX_SAVE, RX_BACKREF, RX_MATCH };

struct px_inst {
    enum px_op op;
    int x, y;               /* jump targets, save slot, group number or set index */
};

struct px_program {
    struct px_inst *code;
    int length;
    unsigned char (*sets)[32];
    int groups, flags, has_backref;
};

#endif
