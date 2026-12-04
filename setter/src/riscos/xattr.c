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
#include "xattr.h"

void ExtendedAttributes(const char* path)
{
    _kernel_oserror* e;
    char             message[100];
    int              i;

    if(RoEnterWorkDir(path, "TYPES")) return;

    log_write("Creating files with RISC OS file types and load/execution addresses.\n");

    for(i = 0; i < KNOWN_RISCOS_TYPES; i++)
    {
        memset(message, 0, sizeof(message));
        sprintf(message, "This is a %s.\n", riscos_types[i].description);

        e = RoSave(riscos_types[i].filename,
                   riscos_types[i].filetype < 0 ? RO_TYPE_DATA : riscos_types[i].filetype,
                   message,
                   strlen(message));

        if(e == NULL && riscos_types[i].filetype < 0)
            e = RoSetLoadExec(riscos_types[i].filename, riscos_types[i].load, riscos_types[i].exec);

        RoLogResult(riscos_types[i].filename, e);
    }
}
