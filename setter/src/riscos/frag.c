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

#include <stdlib.h>

#include "../include/consts.h"
#include "../include/defs.h"
#include "../log.h"
#include "rofs.h"

static void WriteFragFile(const char* filename, size_t size)
{
    _kernel_oserror* e;
    unsigned char*   buffer;
    size_t           i;

    buffer = malloc(size);

    if(buffer == NULL)
    {
        log_write("\tFile name = \"%s\", size = %d, cannot allocate memory\n", filename, (int)size);
        return;
    }

    for(i = 0; i < size; i++) buffer[i] = clauniaBytes[i % CLAUNIA_SIZE];

    e = RoSave(filename, RO_TYPE_DATA, buffer, (int)size);
    free(buffer);

    if(e == NULL)
        log_write("\tFile name = \"%s\", size = %d, rc = 0\n", filename, (int)size);
    else
        log_write("\tFile name = \"%s\", size = %d, rc = 0x%X (%s)\n", filename, (int)size, e->errnum, e->errmess);
}

static void DeleteFragFile(const char* filename)
{
    _kernel_oserror* e;

    log_write("\tDeleting \"%s\".\n", filename);
    e = RoDelete(filename);

    if(e != NULL) log_write("\tError deleting \"%s\": 0x%X (%s)\n", filename, e->errnum, e->errmess);
}

void Fragmentation(const char* path, size_t clusterSize)
{
    size_t halfCluster             = clusterSize / 2;
    size_t quarterCluster          = clusterSize / 4;
    size_t twoCluster              = clusterSize * 2;
    size_t threeQuartersCluster    = halfCluster + quarterCluster;
    size_t twoAndThreeQuartCluster = threeQuartersCluster + twoCluster;

    if(RoEnterWorkDir(path, "FRAGS")) return;

    log_write("Creating fragmented files.\n");

    WriteFragFile("HALFCLST", halfCluster);
    WriteFragFile("QUARCLST", quarterCluster);
    WriteFragFile("TWOCLST", twoCluster);
    WriteFragFile("TRQTCLST", threeQuartersCluster);
    WriteFragFile("TWTQCLST", twoAndThreeQuartCluster);
    WriteFragFile("TWO1", twoCluster);
    WriteFragFile("TWO2", twoCluster);
    WriteFragFile("TWO3", twoCluster);

    DeleteFragFile("TWO2");

    WriteFragFile("FRAGTHRQ", threeQuartersCluster);

    DeleteFragFile("TWO1");
    DeleteFragFile("TWO3");

    WriteFragFile("FRAGSIXQ", twoAndThreeQuartCluster);
}
