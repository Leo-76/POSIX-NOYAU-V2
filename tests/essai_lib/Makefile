PROG = essai_lib
TOP = ../..
LIBS = $(B)/libcodec.a $(B)/libjson.a $(B)/libini.a $(B)/libv7.a $(B)/libutil.a $(B)/libsbuf.a $(B)/libmd.a $(B)/libexecinfo.a
include $(TOP)/share/mk/bsd.prog.mk
# pour l'essai de backtrace ; apres l'inclusion, qui redefinit les options
UFLAGS += -fno-omit-frame-pointer
$(B)/u/bin/essai_lib.o: essais_bsd.h
