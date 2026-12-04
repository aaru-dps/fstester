/****************************************************************************
Aaru Data Preservation Suite
-----------------------------------------------------------------------------

    Author(s)      : Natalia Portillo

--[ License ] ---------------------------------------------------------------
     This program is free software: you can redistribute it and/or modify
     it under the terms of the GNU General Public License as
     published by the Free Software Foundation, either version 3 of the
     License, or (at your option) any later version.

     This program is distributed in the hope that it will be useful,
     but WITHOUT ANY WARRANTY; without even the implied warranty of
     MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
     GNU General Public License for more details.

     You should have received a copy of the GNU General Public License
     along with this program.  If not, see <http://www.gnu.org/licenses/>.

-----------------------------------------------------------------------------
Copyright (C) 2011-2026 Natalia Portillo
*****************************************************************************/

#ifndef AARU_FSTESTER_SETTER_SRC_RISCOS_ROFS_H_
#define AARU_FSTESTER_SETTER_SRC_RISCOS_ROFS_H_

#include <kernel.h>

/* RISC OS file types */
#define RO_TYPE_TEXT 0xFFF
#define RO_TYPE_DATA 0xFFD

/* RISC OS file access bits (OS_File 4) */
#define RO_ATTR_OWNER_READ 0x01
#define RO_ATTR_OWNER_WRITE 0x02
#define RO_ATTR_LOCKED 0x08
#define RO_ATTR_PUBLIC_READ 0x10
#define RO_ATTR_PUBLIC_WRITE 0x20

/* Returns the canonical form of path, or path itself if it cannot be canonicalised */
const char* RoCanonical(const char* path);

/* Changes the current directory to path, creates dirname inside it and enters it.
   Logs and returns non-zero on failure. */
int RoEnterWorkDir(const char* path, const char* dirname);

_kernel_oserror* RoChdir(const char* path);
_kernel_oserror* RoMkdir(const char* name);
_kernel_oserror* RoSave(const char* name, int filetype, const void* data, int length);
_kernel_oserror* RoCreate(const char* name, int filetype, int length);
_kernel_oserror* RoDelete(const char* name);
_kernel_oserror* RoSetAccess(const char* name, int access);
_kernel_oserror* RoSetLoadExec(const char* name, unsigned int load, unsigned int exec);

/* Error number of e, or 0 if e is NULL */
int RoErrNum(const _kernel_oserror* e);

/* Logs the standard result line for a file operation */
void RoLogResult(const char* name, const _kernel_oserror* e);

#endif
