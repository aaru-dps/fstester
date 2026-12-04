#!/bin/sh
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

# Builds the SharedCLibrary stubs (libscl) for 26-bit (APCS-26, ARM2) programs from GCCSDK 3.4.6's sources.
# GCCSDK only builds them for 32-bit; assembling stubs.s with -apcs26 selects its 26-bit startup code, which
# calls SharedCLibrary_LibInitAPCS_R, as the SharedCLibrary in the RISC OS 3 ROM expects.
#
# Usage: mkscl26.sh <GCCSDK source gcc directory> <install prefix>
# Installs into <prefix>/bin/arm-riscos-aof/3_4/apcs26/abs/libscl/libscl.o

set -e

SRC="$1/libscl"
PREFIX="$2"
CC="$PREFIX/bin/gcc"
AR="$PREFIX/bin/libfile"
OUT="$PREFIX/bin/arm-riscos-aof/3_4/apcs26/abs/libscl"
OBJ=/tmp/libscl26
CFLAGS="-O2 -mpoke-function-name -mcpu=arm2 -mapcs-26 -mlibscl -mno-module"

rm -rf "$OBJ"
mkdir -p "$OBJ" "$OUT"
cd "$SRC"

OBJS=""
for f in unistd.c stubs.s _os.s _riscosify.s ../unixlib/source/common/riscosify.c \
         stdio/fdopen.c stdio/fileno.c \
         stdlib/div.c stdlib/_exit.c stdlib/strtof.c stdlib/strtold.c stdlib/strtoll.c stdlib/strtoull.c \
         string/strdup.c time/times.c gcc-compat/*.s math/*.s; do
  o="$OBJ/$(echo "$f" | tr '/.' '__').o"
  $CC $CFLAGS -DRO_ENV=\"GCC\" -isystem . -c "$f" -o "$o"
  OBJS="$OBJS $o"
done

rm -f "$OUT/libscl.o"
"$AR" -c "$OUT/libscl.o" $OBJS
echo "Built $OUT/libscl.o from $(echo $OBJS | wc -w) objects"
