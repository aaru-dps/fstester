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

void DeleteFiles(const char* path)
{
    char filename[9];
    int  pos;
    int  handle;

    if(NwEnterWorkingDirectory(path, "DELETED")) return;

    /* Deleted files are kept as salvageable by NetWare until purged */
    log_write("Creating and deleting files.\n");

    for(pos = 0; pos < 64; pos++)
    {
        memset(filename, 0, sizeof(filename));
        sprintf(filename, "%X", pos);

        handle = open(filename, NW_CREATE_FLAGS, NW_CREATE_MODE);

        if(handle < 0) break;

        close(handle);
        unlink(filename);
    }
}
