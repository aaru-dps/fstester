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

/* Creates a file filled with the CLAUNIA pattern and logs the result */
static void nw_create_pattern_file(const char* filename, size_t size)
{
    unsigned char* buffer;
    size_t         i;
    int            handle;
    int            rc = 0, wRc = 0, cRc = 0;

    handle = open(filename, NW_CREATE_FLAGS, NW_CREATE_MODE);

    if(handle < 0)
        rc = errno;
    else
    {
        buffer = malloc(size);

        if(buffer == NULL)
            wRc = ENOMEM;
        else
        {
            for(i = 0; i < size; i++) buffer[i] = clauniaBytes[i % CLAUNIA_SIZE];

            if(write(handle, buffer, size) != (int)size) wRc = errno ? errno : -1;

            free(buffer);
        }

        cRc = close(handle) ? errno : 0;
    }

    log_write("\tFile name = \"%s\", size = %lu, rc = %d, wRc = %d, cRc = %d\n",
              filename,
              (unsigned long)size,
              rc,
              wRc,
              cRc);
}

static void nw_delete_file(const char* filename)
{
    log_write("\tDeleting \"%s\".\n", filename);
    unlink(filename);
}

void Fragmentation(const char* path, size_t clusterSize)
{
    size_t halfCluster             = clusterSize / 2;
    size_t quarterCluster          = clusterSize / 4;
    size_t twoCluster              = clusterSize * 2;
    size_t threeQuartersCluster    = halfCluster + quarterCluster;
    size_t twoAndThreeQuartCluster = threeQuartersCluster + twoCluster;

    if(clusterSize == 0)
    {
        log_write("Unknown block size, cannot test fragmentation.\n");
        return;
    }

    if(NwEnterWorkingDirectory(path, "FRAGS")) return;

    log_write("Creating fragmented files.\n");

    nw_create_pattern_file("HALFCLST", halfCluster);
    nw_create_pattern_file("QUARCLST", quarterCluster);
    nw_create_pattern_file("TWOCLST", twoCluster);
    nw_create_pattern_file("TRQTCLST", threeQuartersCluster);
    nw_create_pattern_file("TWTQCLST", twoAndThreeQuartCluster);
    nw_create_pattern_file("TWO1", twoCluster);
    nw_create_pattern_file("TWO2", twoCluster);
    nw_create_pattern_file("TWO3", twoCluster);
    nw_delete_file("TWO2");
    nw_create_pattern_file("FRAGTHRQ", threeQuartersCluster);
    nw_delete_file("TWO1");
    nw_delete_file("TWO3");
    nw_create_pattern_file("FRAGSIXQ", twoAndThreeQuartCluster);
}
