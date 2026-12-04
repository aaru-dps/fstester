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

#include <kernel.h>
#include <stdio.h>
#include <string.h>
#include <swis.h>

#include "../include/defs.h"
#include "../log.h"
#include "rofs.h"

static int SwiNumber(const char* fs, const char* name)
{
    _kernel_swi_regs regs;
    char             swiName[64];

    if(strlen(fs) + strlen(name) + 2 > sizeof(swiName)) return -1;

    sprintf(swiName, "%s_%s", fs, name);

    regs.r[1] = (int)swiName;

    if(_kernel_swi(OS_SWINumberFromString, &regs, &regs) != NULL) return -1;

    return regs.r[0];
}

void GetVolumeInfo(const char* path, size_t* clusterSize)
{
    _kernel_swi_regs regs;
    _kernel_oserror* e;
    const char*      canonical;
    const char*      separator;
    char             fs[32];
    char             disc[64];
    char             discName[11];
    unsigned char    record[64];
    int              describeSwi;
    int              freeSwi;
    size_t           len;

    *clusterSize = 1024;

    canonical = RoCanonical(path);

    log_write("Volume information:\n");
    log_write("\tPath: %s\n", canonical);

    /* Canonical paths look like FS::Disc.$.Path */
    separator = strstr(canonical, "::");

    if(separator == NULL)
    {
        log_write("\tCannot determine filing system, assuming 1024 bytes per allocation unit.\n");
        return;
    }

    len = separator - canonical;
    if(len >= sizeof(fs)) len = sizeof(fs) - 1;
    memset(fs, 0, sizeof(fs));
    memcpy(fs, canonical, len);

    separator += 2;
    len = strcspn(separator, ".");
    if(len >= sizeof(disc)) len = sizeof(disc) - 1;
    memset(disc, 0, sizeof(disc));
    memcpy(disc, separator, len);

    log_write("\tFiling system: %s\n", fs);
    log_write("\tDisc: %s\n", disc);

    describeSwi = SwiNumber(fs, "DescribeDisc");
    freeSwi     = SwiNumber(fs, "FreeSpace");

    if(describeSwi < 0)
    {
        log_write("\tNot a FileCore filing system, assuming 1024 bytes per allocation unit.\n");
        return;
    }

    memset(record, 0, sizeof(record));
    regs.r[0] = (int)disc;
    regs.r[1] = (int)record;
    e         = _kernel_swi(describeSwi, &regs, &regs);

    if(e != NULL)
    {
        log_write("\tError 0x%X describing disc: %s\n", e->errnum, e->errmess);
        log_write("\tAssuming 1024 bytes per allocation unit.\n");
        return;
    }

    memset(discName, 0, sizeof(discName));
    memcpy(discName, record + 22, 10);

    log_write("\tBytes per sector: %d\n", 1 << record[0]);
    log_write("\tSectors per track: %d\n", record[1]);
    log_write("\tHeads: %d\n", record[2]);
    log_write("\tDensity: %d\n", record[3]);
    log_write("\tFragment ID length: %d bits\n", record[4]);
    log_write("\tBytes per map bit: %d\n", 1 << record[5]);
    log_write("\tMap zones: %d (%s map)\n", record[9], record[9] == 0 ? "old" : "new");
    log_write("\tDisc size: %lu bytes\n",
              (unsigned long)record[16] | ((unsigned long)record[17] << 8) | ((unsigned long)record[18] << 16) |
                  ((unsigned long)record[19] << 24));
    log_write("\tDisc ID: &%04X\n", record[20] | (record[21] << 8));
    log_write("\tDisc name: %s\n", discName);

    if(record[9] == 0)
        *clusterSize = (size_t)1 << record[0];
    else
        *clusterSize = (size_t)1 << record[5];

    log_write("\tUsing %d bytes as allocation unit.\n", (int)*clusterSize);

    if(freeSwi < 0) return;

    regs.r[0] = (int)disc;
    e         = _kernel_swi(freeSwi, &regs, &regs);

    if(e != NULL)
        log_write("\tError 0x%X reading free space: %s\n", e->errnum, e->errmess);
    else
    {
        log_write("\tFree space: %lu bytes\n", (unsigned long)(unsigned int)regs.r[0]);
        log_write("\tLargest object: %lu bytes\n", (unsigned long)(unsigned int)regs.r[1]);
    }
}
