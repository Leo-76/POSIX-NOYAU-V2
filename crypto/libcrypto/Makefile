OBJS = sha256.o sha512.o hmac.o pbkdf2.o chacha20.o poly1305.o aead.o secret.o
ARCHIVE = libcrypto.a
TOP = ../..
OBJDIR = $(TOP)/build/u/crypto
vpath sha256.c $(TOP)/sys/crypto          # partage avec le noyau
include $(TOP)/share/mk/bsd.lib.mk
