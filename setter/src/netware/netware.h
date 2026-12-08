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

#ifndef AARU_FSTESTER_SETTER_SRC_NETWARE_H
#define AARU_FSTESTER_SETTER_SRC_NETWARE_H

/* NetWare CLIB headers, from the Novell NDK */
#include <errno.h>
#include <fcntl.h>
#include <nwfattr.h>
#include <nwtypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* Permissions for files created with open() */
#define NW_CREATE_MODE (S_IREAD | S_IWRITE)

/* Flags to create a new file with open(), fails if it exists */
#define NW_CREATE_FLAGS (O_RDWR | O_CREAT | O_EXCL | O_BINARY)

/* Implemented in volume.c */

/* Changes to the target path, creates the working directory, and changes into it.
 * Logs and returns non-zero on error. */
int NwEnterWorkingDirectory(const char* path, const char* dirname);

/* Gets the volume number where the path resides, or -1 on error */
int NwGetVolumeNumber(const char* path);

/* Returns non-zero if the name space is loaded on the volume where the path resides */
int NwIsNameSpaceLoaded(const char* path, int nameSpace);

/* Returns the printable name of a name space number */
const char* NwNameSpaceName(int nameSpace);

/* Writes a NUL terminated string to an open file, returns 0 or errno */
int NwWriteString(int handle, const char* text);

#endif
