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

void DirectoryDepth(const char* path)
{
    _kernel_oserror* e = NULL;
    char             dirname[9];
    int              pos;

    if(RoEnterWorkDir(path, "DEPTH")) return;

    log_write("Creating deepest directory tree.\n");

    for(pos = 0; pos < 100; pos++)
    {
        memset(dirname, 0, sizeof(dirname));
        sprintf(dirname, "%08d", pos);

        e = RoMkdir(dirname);
        if(e == NULL) e = RoChdir(dirname);
        if(e != NULL) break;
    }

    log_write("\tCreated %d levels of directory hierarchy\n", pos);

    if(e != NULL) log_write("\tStopped by error 0x%X (%s)\n", e->errnum, e->errmess);
}
