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

#include "../include/defs.h"
#include "../log.h"
#include "netware.h"

void MillionFiles(const char* path)
{
    char          filename[9];
    unsigned long pos;
    int           handle;

    if(NwEnterWorkingDirectory(path, "MILLION")) return;

    log_write("Creating lots of files.\n");

    for(pos = 0; pos < 1000; pos++)
    {
        memset(filename, 0, sizeof(filename));
        sprintf(filename, "%08lu", pos);

        handle = open(filename, NW_CREATE_FLAGS, NW_CREATE_MODE);

        if(handle < 0) break;

        close(handle);
    }

    log_write("\tCreated %lu files\n", pos);
}
