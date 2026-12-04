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

#include <string.h>

#include "../include/defs.h"
#include "../log.h"
#include "attr.h"

void FileAttributes(const char* path)
{
    _kernel_oserror* e;
    int              i;

    if(RoEnterWorkDir(path, "ATTRS")) return;

    log_write("Creating attributes files.\n");

    for(i = 0; i < KNOWN_RISCOS_ATTRS; i++)
    {
        e = RoSave(riscos_attrs[i].filename,
                   RO_TYPE_TEXT,
                   riscos_attrs[i].contents,
                   strlen(riscos_attrs[i].contents));

        if(e == NULL) e = RoSetAccess(riscos_attrs[i].filename, riscos_attrs[i].attr);

        RoLogResult(riscos_attrs[i].filename, e);
    }
}
