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
#include "rotime.h"

void Timestamps(const char* path)
{
    _kernel_oserror* e;
    char             message[300];
    int              i;

    if(RoEnterWorkDir(path, "TIMES")) return;

    log_write("Creating timestamped files.\n");

    for(i = 0; i < KNOWN_RISCOS_TIMES; i++)
    {
        memset(message, 0, sizeof(message));
        sprintf(message, DATETIME_FORMAT, riscos_times[i].date, riscos_times[i].definition);

        e = RoSave(riscos_times[i].filename, RO_TYPE_TEXT, message, strlen(message));

        /* Load address 0xFFFtttdd: typed file, file type &FFF (Text), dd is the time stamp high byte */
        if(e == NULL)
            e = RoSetLoadExec(riscos_times[i].filename,
                              0xFFFFFF00 | riscos_times[i].high,
                              riscos_times[i].low);

        RoLogResult(riscos_times[i].filename, e);
    }
}
