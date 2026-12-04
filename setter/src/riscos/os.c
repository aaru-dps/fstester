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
#include <swis.h>

#include "../include/defs.h"
#include "../log.h"

static const char* OsIdentifierName(int id)
{
    switch(id)
    {
        case 0xA0: return "Arthur 1.20";
        case 0xA1: return "RISC OS 2.00";
        case 0xA2: return "RISC OS 2.01";
        case 0xA3: return "RISC OS 3.00";
        case 0xA4: return "RISC OS 3.10 or 3.11";
        case 0xA5: return "RISC OS 3.50";
        case 0xA6: return "RISC OS 3.60";
        case 0xA7: return "RISC OS 3.70 or 3.71";
        case 0xA8: return "RISC OS 4";
        default: return "unknown";
    }
}

static void LogModuleHelp(const char* module)
{
    _kernel_swi_regs regs;
    const char*      base;
    int              helpOffset;

    /* OS_Module 18: look up module, returns its base address in R3 */
    regs.r[0] = 18;
    regs.r[1] = (int)module;

    if(_kernel_swi(OS_Module, &regs, &regs) != NULL)
    {
        log_write("\t%s module not found\n", module);
        return;
    }

    base       = (const char*)regs.r[3];
    helpOffset = *(const int*)(base + 0x14);

    if(helpOffset == 0)
        log_write("\t%s module present, no help string\n", module);
    else
        log_write("\t%s module: %s\n", module, base + helpOffset);
}

void GetOsInfo()
{
    _kernel_swi_regs regs;
    _kernel_oserror* e;

    log_write("OS information:\n");

    /* OS_Byte 0 with R1 = 0 returns the OS version string as an error */
    regs.r[0] = 0;
    regs.r[1] = 0;
    e         = _kernel_swi(OS_Byte, &regs, &regs);
    if(e != NULL) log_write("\tOS version: %s\n", e->errmess);

    /* OS_Byte 129 with R1 = 0 and R2 = 255 returns the OS identifier in R1 */
    regs.r[0] = 129;
    regs.r[1] = 0;
    regs.r[2] = 255;
    if(_kernel_swi(OS_Byte, &regs, &regs) == NULL)
        log_write("\tOS identifier: &%02X (%s)\n", regs.r[1] & 0xFF, OsIdentifierName(regs.r[1] & 0xFF));

    LogModuleHelp("UtilityModule");
    LogModuleHelp("FileSwitch");
    LogModuleHelp("FileCore");
    LogModuleHelp("SharedCLibrary");

    if(_kernel_swi(OS_ReadMemMapInfo, &regs, &regs) == NULL)
        log_write("\tMemory: %d pages of %d bytes (%d KiB)\n", regs.r[1], regs.r[0], (regs.r[0] / 1024) * regs.r[1]);

    /* OS_ReadSysInfo 2, not available in all versions */
    regs.r[0] = 2;
    if(_kernel_swi(OS_ReadSysInfo, &regs, &regs) == NULL)
        log_write("\tHardware configuration: &%08X &%08X &%08X, unique ID &%08X%08X\n",
                  regs.r[0],
                  regs.r[1],
                  regs.r[2],
                  regs.r[4],
                  regs.r[3]);
}
