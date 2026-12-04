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

# Builds a cross compiler for 26-bit Acorn RISC OS (ARM2, APCS-26) using only the SharedCLibrary:
# GCCSDK 3.4.6 as patched by https://github.com/acorn-playground/gcc-apcs26 to work on 64-bit hosts,
# plus 26-bit builds of the SharedCLibrary stubs (libscl) and libgcc, which that project does not build.
#
# Installs into /opt/gccsdk26. Compile with:
#   /opt/gccsdk26/bin/gcc -mcpu=arm2 -mapcs-26 -mlibscl -L/opt/gccsdk26/bin/arm-riscos-aof/3_4/apcs26/abs/libscl

FROM ubuntu:24.04

ARG GCC_APCS26_REPO=https://github.com/acorn-playground/gcc-apcs26
ARG GCC_APCS26_COMMIT=17d30b1502d341817596df4c30747947b4dc0ac9

ENV GCCSDK=/opt/gccsdk26

RUN apt-get update \
 && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
    bison ca-certificates clang flex git m4 make patch tar xz-utils \
 && rm -rf /var/lib/apt/lists/*

COPY mkscl26.sh libgcc26.mk /opt/scripts/

RUN git clone "$GCC_APCS26_REPO" /opt/src \
 && cd /opt/src \
 && git checkout "$GCC_APCS26_COMMIT" \
 && PREFIX="$GCCSDK" CC=clang JOBS="$(nproc)" ./build.sh \
 && SDKSRC="$(echo /opt/src/build/gccsdk-*/gcc)" \
 && sh /opt/scripts/mkscl26.sh "$SDKSRC" "$GCCSDK" \
 && mkdir -p "$GCCSDK/riscos-dist/!gcc/bin/arm-riscos-aof/3_4/apcs26/abs/libscl/o" \
 && make -C "$SDKSRC" -f /opt/scripts/libgcc26.mk libgcc26 \
 && test -f "$GCCSDK/bin/arm-riscos-aof/3_4/apcs26/abs/libscl/libscl.o" \
 && test -f "$GCCSDK/bin/arm-riscos-aof/3_4/apcs26/abs/libscl/libgcc.o" \
 && cd / \
 && rm -rf /opt/src /tmp/libscl26

ENV PATH=/opt/gccsdk26/bin:$PATH
