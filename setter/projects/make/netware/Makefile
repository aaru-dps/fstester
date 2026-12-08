# /****************************************************************************
# Aaru Data Preservation Suite
# -----------------------------------------------------------------------------
#
#     Author(s)      : Natalia Portillo
#
# --[ License ] ---------------------------------------------------------------
#      This program is free software: you can redistribute it and/or modify
#      it under the terms of the GNU General Public License as
#      published by the Free Software Foundation, either version 3 of the
#      License, or (at your option) any later version.
#
#      This program is distributed in the hope that it will be useful,
#      but WITHOUT ANY WARRANTY; without even the implied warranty of
#      MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
#      GNU General Public License for more details.
#
#      You should have received a copy of the GNU General Public License
#      along with this program.  If not, see <http://www.gnu.org/licenses/>.
#
# -----------------------------------------------------------------------------
# Copyright (C) 2011-2026 Natalia Portillo
# *****************************************************************************/

# Builds fssetter.nlm for Novell NetWare 3.12 and later, using the CLIB runtime.
# Needs a host build of OpenWatcom (1.9 or 2.0) and the Novell CLIB NDK
# (novell-clib-devel-2008.02.27, the directory that holds imports/ and include/).
# Run with GNU make: make WATCOM=/opt/watcom NOVELLNDK=/opt/novell-ndk

# Where OpenWatcom is installed
WATCOM    ?= /opt/watcom

# Where the Novell CLIB NDK is installed
NOVELLNDK ?= /opt/novell-ndk

# Host binaries directory of OpenWatcom
WBIN := $(firstword $(dir $(wildcard $(WATCOM)/binl64/wcc386 $(WATCOM)/binl/wcc386 \
                                     $(WATCOM)/bino64/wcc386 $(WATCOM)/binnt64/wcc386.exe \
                                     $(WATCOM)/binnt/wcc386.exe)))

# Directory with main and log source files
MAINDIR = ../../../src

# Directory with main platform source files
SRCDIR  = $(MAINDIR)/netware

# Directory where objects are placed
OBJDIR  = obj

# Source files
SOURCE  = $(MAINDIR)/log.c $(MAINDIR)/main.c $(SRCDIR)/attr.c $(SRCDIR)/deleted.c \
          $(SRCDIR)/dirdepth.c $(SRCDIR)/filename.c $(SRCDIR)/files.c $(SRCDIR)/frag.c \
          $(SRCDIR)/links.c $(SRCDIR)/os.c $(SRCDIR)/perms.c $(SRCDIR)/rsrcfork.c \
          $(SRCDIR)/sparse.c $(SRCDIR)/time.c $(SRCDIR)/volume.c $(SRCDIR)/xattr.c

# Object files
OBJS    = $(addprefix $(OBJDIR)/,$(notdir $(SOURCE:.c=.obj)))

# Header files
HEADER  = $(MAINDIR)/log.h $(MAINDIR)/main.h $(MAINDIR)/include/defs.h $(MAINDIR)/include/consts.h \
          $(SRCDIR)/netware.h

# Outfile
OUT     = fssetter.nlm

CC      = $(WBIN)wcc386
LD      = $(WBIN)wlink

# Compiler flags, as the NDK samples use them: small flat model, stack calling convention,
# byte packing, Novell headers only (-x ignores the OpenWatcom headers).
CFLAGS  = -bt=netware -zq -w4 -ms -zp1 -3s -ox -dN_PLAT_NLM -x \
          -i=$(NOVELLNDK)/include/nlm -i=$(NOVELLNDK)/include/nlm/nit -i=$(NOVELLNDK)/include

# NLM version, from AARU_FSTESTER_VERSION
NLMVER  = 4.5.99

vpath %.c $(MAINDIR) $(SRCDIR)

all: check $(OUT)

# Fail early, and clearly, when a tool is missing
check:
ifeq ($(WBIN),)
	$(error OpenWatcom not found in WATCOM=$(WATCOM). Install it or run make WATCOM=/path/to/watcom)
endif
ifeq ($(wildcard $(NOVELLNDK)/imports/clib.imp),)
	$(error Novell CLIB NDK not found in NOVELLNDK=$(NOVELLNDK) (no imports/clib.imp). Run make NOVELLNDK=/path/to/ndk)
endif
	@echo "Using OpenWatcom from $(WBIN) and the Novell NDK from $(NOVELLNDK)"

$(OUT): $(OBJS) $(OBJDIR)/fssetter.lnk
	WATCOM=$(WATCOM) $(LD) @$(OBJDIR)/fssetter.lnk

$(OBJDIR)/fssetter.lnk: Makefile | $(OBJDIR)
	@echo "format novell nlm 'Aaru Filesystem Tester (Setter)'" > $@
	@echo "name $(OUT)" >> $@
	@echo "option quiet" >> $@
	@echo "option caseexact" >> $@
	@echo "option nodefaultlibs" >> $@
	@echo "option screenname 'fssetter'" >> $@
	@echo "option threadname 'fssetter'" >> $@
	@echo "option stack=32k" >> $@
	@echo "option version=$(NLMVER)" >> $@
	@echo "option copyright 'Copyright (C) 2011-2026 Natalia Portillo'" >> $@
	@echo "option map=$(OBJDIR)/fssetter.map" >> $@
	@echo "option start=_Prelude" >> $@
	@echo "option exit=_Stop" >> $@
	@echo "alias __WATCOM_Prelude=_Prelude" >> $@
	@echo "file $(NOVELLNDK)/imports/prelude.obj" >> $@
	@for o in $(OBJS); do echo "file $$o" >> $@; done
	@echo "module clib" >> $@
	@echo "import @$(NOVELLNDK)/imports/clib.imp" >> $@

$(OBJDIR)/%.obj: %.c $(HEADER) | check $(OBJDIR)
	$(CC) $(CFLAGS) -fo=$@ $<

$(OBJDIR):
	mkdir -p $(OBJDIR)

# clean house
clean:
	rm -rf $(OBJDIR) $(OUT)

.PHONY: all check clean
