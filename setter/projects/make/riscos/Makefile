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

# Builds fssetter for 26-bit Acorn RISC OS 3.1 and later with GCCSDK 3.4.6 and the SharedCLibrary.
# Run it through build.sh, which provides the cross compiler in a Docker container.

# Where the 26-bit GCCSDK is installed
GCCSDK ?= /opt/gccsdk26

# Directory with main and log source files
MAINDIR  = ../../../src

# Directory with main platform source files
SRCDIR = $(MAINDIR)/riscos

# Object files
OBJS	= $(MAINDIR)/log.o $(MAINDIR)/main.o $(SRCDIR)/attr.o $(SRCDIR)/dirdepth.o \
		  $(SRCDIR)/files.o $(SRCDIR)/links.o $(SRCDIR)/perms.o $(SRCDIR)/rsrcfork.o \
		  $(SRCDIR)/time.o $(SRCDIR)/volume.o $(SRCDIR)/xattr.o $(SRCDIR)/deleted.o \
		  $(SRCDIR)/filename.o $(SRCDIR)/frag.o $(SRCDIR)/os.o $(SRCDIR)/sparse.o \
		  $(SRCDIR)/rofs.o

# Source files
SOURCE	= $(MAINDIR)/log.c $(MAINDIR)/main.c $(SRCDIR)/attr.c $(SRCDIR)/dirdepth.c \
		  $(SRCDIR)/files.c $(SRCDIR)/links.c $(SRCDIR)/perms.c $(SRCDIR)/rsrcfork.c \
		  $(SRCDIR)/time.c $(SRCDIR)/volume.c $(SRCDIR)/xattr.c $(SRCDIR)/deleted.c \
		  $(SRCDIR)/filename.c $(SRCDIR)/frag.c $(SRCDIR)/os.c $(SRCDIR)/sparse.c \
		  $(SRCDIR)/rofs.c

# Header files
HEADER	= $(MAINDIR)/log.h $(MAINDIR)/main.h $(MAINDIR)/include/defs.h $(MAINDIR)/include/consts.h \
		  $(SRCDIR)/attr.h $(SRCDIR)/rofs.h $(SRCDIR)/rotime.h $(SRCDIR)/xattr.h

# Outfile, ,ff8 gives it the Absolute file type when copied by HostFS, ImageFS or similar
OUT	= fssetter,ff8

CC	= $(GCCSDK)/bin/gcc

# Linker flags. The 26-bit libraries are not in GCC's default search path.
LFLAGS	= -mcpu=arm2 -mapcs-26 -mlibscl -L$(GCCSDK)/bin/arm-riscos-aof/3_4/apcs26/abs/libscl

# Compiler flags. ARM2 instructions, 26-bit APCS, SharedCLibrary.
CFLAGS  = -O2 -Wall -mcpu=arm2 -mapcs-26 -mlibscl

all: $(OUT)

$(OUT): $(OBJS)
	$(CC) -o $@ $^ $(LFLAGS)

%.o: %.c $(HEADER)
	$(CC) $(CFLAGS) -c -o $@ $<

# clean house
clean:
	rm -f $(OBJS) $(OUT)
