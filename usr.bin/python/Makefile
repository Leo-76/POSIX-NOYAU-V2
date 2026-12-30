# python : MicroPython (contrib/micropython) compile avec la bibliotheque du depot
TOP = ../..
PROG = python
LIBS = $(B)/libupython.a
UPY = $(TOP)/contrib/micropython
include $(TOP)/share/mk/bsd.prog.mk

UPYFLAGS = $(UFLAGS) -iquote . -I$(UPY) -I. -Wno-all -Wno-extra -DFFCONF_H='"lib/oofatfs/ffconf.h"'
UPYOBJ = $(patsubst %.c,$(B)/u/upy/%.o,$(shell cat $(UPY)/sources.txt))
$(B)/u/upy/%.o: $(UPY)/%.c mpconfigport.h mphalport.h $(ENTETES)
	@mkdir -p $(@D)
	$(CC) $(UPYFLAGS) -c $< -o $@
$(B)/libupython.a: $(UPYOBJ) $(UPY)/sources.txt
	rm -f $@
	$(CROSS)ar rcs $@ $(UPYOBJ)
$(B)/u/bin/python.o: UFLAGS += -I$(UPY) -I.
