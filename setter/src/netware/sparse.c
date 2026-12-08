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

#include "../include/consts.h"
#include "../include/defs.h"
#include "../log.h"
#include "netware.h"

/* Writes the CLAUNIA pattern from the current position, returns 0 or errno */
static int nw_write_pattern(int handle, long size)
{
    long i;

    for(i = 0; i < size; i += CLAUNIA_SIZE)
        if(write(handle, clauniaBytes, CLAUNIA_SIZE) != CLAUNIA_SIZE) return errno ? errno : -1;

    return 0;
}

/* Creates a file with data, a hole made by seeking past the end of file, and more data.
 * NetWare does not allocate the blocks that are skipped this way. */
static void nw_create_sparse_file(const char* filename, long before, long hole, long after)
{
    int handle;
    int rc = 0, wRc = 0, cRc = 0, sRc = 0;

    handle = open(filename, NW_CREATE_FLAGS, NW_CREATE_MODE);

    if(handle < 0)
        rc = errno;
    else
    {
        wRc = nw_write_pattern(handle, before);

        if(!wRc && lseek(handle, before + hole, SEEK_SET) < 0) sRc = errno;

        if(!wRc && !sRc) wRc = nw_write_pattern(handle, after);

        cRc = close(handle) ? errno : 0;
    }

    log_write("\tFile name = \"%s\", size = %ld, rc = %d, wRc = %d, cRc = %d, sRc = %d\n",
              filename,
              before + hole + after,
              rc,
              wRc,
              cRc,
              sRc);
}

void Sparse(const char* path)
{
    if(NwEnterWorkingDirectory(path, "SPARSE")) return;

    log_write("Creating sparse files.\n");

    nw_create_sparse_file("SMALL", 4096, 8192, 4096);
    nw_create_sparse_file("BIG", 32768, 81920, 4096 * 30 - 32768 - 81920);

    /* Bigger than the largest NetWare block size, so it is sparse in any volume */
    nw_create_sparse_file("HUGE", 65536, 1048576, 65536);
}
