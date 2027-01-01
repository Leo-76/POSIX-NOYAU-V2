OBJS = md5.o sha1.o sha2.o sha256.o sha512.o
ARCHIVE = libmd.a
TOP = ../..
OBJDIR = $(TOP)/build/u/md
include $(TOP)/share/mk/bsd.lib.mk
# SHA-256 et SHA-512 sont ceux de crypto/
vpath sha%.c $(TOP)/crypto/libcrypto $(TOP)/sys/crypto
