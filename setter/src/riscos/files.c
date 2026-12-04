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

#include <stdio.h>
#include <string.h>

#include "../include/defs.h"
#include "../log.h"
#include "rofs.h"

void MillionFiles(const char* path)
{
    _kernel_oserror* e = NULL;
    char             filename[9];
    int              pos;

    if(RoEnterWorkDir(path, "MILLION")) return;

    log_write("Creating lots of files.\n");

    for(pos = 0; pos < 1000; pos++)
    {
        memset(filename, 0, sizeof(filename));
        sprintf(filename, "%08d", pos);

        e = RoCreate(filename, RO_TYPE_DATA, 0);
        if(e != NULL) break;
    }

    log_write("\tCreated %d files\n", pos);

    if(e != NULL) log_write("\tStopped by error 0x%X (%s)\n", e->errnum, e->errmess);
}
