CC = sdcc

INCDIR = ../fusion-c/header
LIBDIR = ../fusion-c/lib
BUILDDIR = build
IHXFILE = $(BUILDDIR)/ssh.ihx

SRC = $(wildcard src/*.c)
OBJ = $(SRC:.c=.rel)
TMPFILES =	$(SRC:.c=.asm) \
		$(SRC:.c=.sym) \
		$(SRC:.c=.lst) \
		$(BUILDDIR)/ssh.lk \
		$(BUILDDIR)/ssh.map \
		$(BUILDDIR)/ssh.noi \
		$(IHXFILE)

CRT0 = ../fusion-c/include/crt0_msxdos_advanced.rel

CFLAGS = --out-fmt-ihx --no-std-crt0 -mz80 --opt-code-speed \
	 --verbose --code-loc 0x180 --data-loc 0x0 --disable-warning 196 \
	 --allow-unsafe-read

LIBS = $(LIBDIR)/msx2ansi.lib \
       $(LIBDIR)/fusion.lib \
       $(LIBDIR)/asm.lib

# Set this to the extracted old-ABI helpers when building with SDCC 4.1.0,
# for example: make HELPER_RELS="_itoa.rel _ltoa.rel"
HELPER_RELS ?=

%.rel:  %.c
	@echo
	@echo Compiling $@...
	@echo
	$(CC) $(CFLAGS) -I$(INCDIR) -o $@ -c $<

all:	$(OBJ)
	mkdir -p $(BUILDDIR)
	@echo
	@echo Compiling $(IHXFILE)
	@echo
	$(CC) -o $(IHXFILE) $(CFLAGS) $(CRT0) $(LIBS) $(OBJ) $(HELPER_RELS)
	@echo
	@echo Converting IHX file to COM
	@echo
	hex2bin -e COM $(IHXFILE)
	@echo
	@echo =========================================================
	@echo
	@echo Done. Check for SSH.COM in \"$(BUILDDIR)\" directory
	@echo

# SDCC 4.1.0 with Fusion-C also needs the old-ABI _itoa.rel and _ltoa.rel.
# Extract them from the modified z80.lib and add them to the link, or use
# BUILD_SSH_410.PS1 on Windows. See BUILDINSTRUCTIONS.MD.

.PHONY: clean
clean:
	rm -f $(OBJ) $(TMPFILES) $(BUILDDIR)/ssh.com
