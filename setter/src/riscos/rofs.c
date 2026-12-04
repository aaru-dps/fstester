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
#include <string.h>
#include <swis.h>

#include "../log.h"
#include "rofs.h"

static char        canonicalPath[256];
static const char* canonicalFor = NULL;

const char* RoCanonical(const char* path)
{
    _kernel_swi_regs regs;

    if(path == canonicalFor) return canonicalPath;

    /* OS_FSControl 37: canonicalise path, so later relative paths keep working after changing directory */
    regs.r[0] = 37;
    regs.r[1] = (int)path;
    regs.r[2] = (int)canonicalPath;
    regs.r[3] = 0;
    regs.r[4] = 0;
    regs.r[5] = sizeof(canonicalPath);

    if(_kernel_swi(OS_FSControl, &regs, &regs) != NULL || regs.r[5] < 0) return path;

    canonicalFor = path;
    return canonicalPath;
}

_kernel_oserror* RoChdir(const char* path)
{
    _kernel_swi_regs regs;

    regs.r[0] = 0;
    regs.r[1] = (int)path;

    return _kernel_swi(OS_FSControl, &regs, &regs);
}

_kernel_oserror* RoMkdir(const char* name)
{
    _kernel_swi_regs regs;

    regs.r[0] = 8;
    regs.r[1] = (int)name;
    regs.r[4] = 0;

    return _kernel_swi(OS_File, &regs, &regs);
}

_kernel_oserror* RoSave(const char* name, int filetype, const void* data, int length)
{
    _kernel_swi_regs regs;

    regs.r[0] = 10;
    regs.r[1] = (int)name;
    regs.r[2] = filetype;
    regs.r[4] = (int)data;
    regs.r[5] = (int)data + length;

    return _kernel_swi(OS_File, &regs, &regs);
}

_kernel_oserror* RoCreate(const char* name, int filetype, int length)
{
    _kernel_swi_regs regs;

    regs.r[0] = 11;
    regs.r[1] = (int)name;
    regs.r[2] = filetype;
    regs.r[4] = 0;
    regs.r[5] = length;

    return _kernel_swi(OS_File, &regs, &regs);
}

_kernel_oserror* RoDelete(const char* name)
{
    _kernel_swi_regs regs;

    regs.r[0] = 6;
    regs.r[1] = (int)name;

    return _kernel_swi(OS_File, &regs, &regs);
}

_kernel_oserror* RoSetAccess(const char* name, int access)
{
    _kernel_swi_regs regs;

    regs.r[0] = 4;
    regs.r[1] = (int)name;
    regs.r[5] = access;

    return _kernel_swi(OS_File, &regs, &regs);
}

_kernel_oserror* RoSetLoadExec(const char* name, unsigned int load, unsigned int exec)
{
    _kernel_swi_regs regs;
    _kernel_oserror* e;

    regs.r[0] = 2;
    regs.r[1] = (int)name;
    regs.r[2] = (int)load;

    e = _kernel_swi(OS_File, &regs, &regs);
    if(e != NULL) return e;

    regs.r[0] = 3;
    regs.r[1] = (int)name;
    regs.r[3] = (int)exec;

    return _kernel_swi(OS_File, &regs, &regs);
}

int RoErrNum(const _kernel_oserror* e) { return e == NULL ? 0 : e->errnum; }

void RoLogResult(const char* name, const _kernel_oserror* e)
{
    if(e == NULL)
        log_write("\tFile name = \"%s\", rc = 0\n", name);
    else
        log_write("\tFile name = \"%s\", rc = 0x%X (%s)\n", name, e->errnum, e->errmess);
}

int RoEnterWorkDir(const char* path, const char* dirname)
{
    _kernel_oserror* e;

    e = RoChdir(RoCanonical(path));

    if(e == NULL) e = RoMkdir(dirname);

    if(e == NULL) e = RoChdir(dirname);

    if(e != NULL)
    {
        log_write("Cannot create working directory: %s\n", e->errmess);
        return 1;
    }

    return 0;
}
