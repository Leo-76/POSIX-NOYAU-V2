#ifndef PX_KTERMIOS_H
#define PX_KTERMIOS_H

#include <termios.h>

/* struct termios as the TCGETS/TCSETS ioctls see it. */
struct px_ktermios {
    tcflag_t c_iflag, c_oflag, c_cflag, c_lflag;
    cc_t c_line;
    cc_t c_cc[19];
};

#endif
