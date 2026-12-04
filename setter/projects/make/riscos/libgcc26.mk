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

# Builds libgcc for 26-bit (APCS-26, ARM2) SharedCLibrary programs. GCCSDK 3.4.6 only builds 32-bit libgcc.
# Run from the GCCSDK source "gcc" directory: make -f libgcc26.mk libgcc26
# Installs into <prefix>/bin/arm-riscos-aof/3_4/apcs26/abs/libscl/libgcc.o

include Makefile

libgcc26:
	$(MAKE) -C gcc libgcc "TRG=apcs26/abs/libscl" "CFL=-mlibscl -mno-module -mcpu=arm2 -mapcs-26" "STAGE=stage2"
