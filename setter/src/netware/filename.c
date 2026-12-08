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

#include <nwadv.h>
#include <nwnspace.h>
#include <nwthread.h>

#include "../include/consts.h"
#include "../include/defs.h"
#include "../log.h"
#include "netware.h"

/* UseAccurateCaseForPaths only exists in newer CLIBs, so it is resolved at run time,
 * otherwise NetWare 3.x would refuse to load the NLM */
typedef void (*_nw_use_accurate_case_for_paths)(int yesno);

typedef struct
{
    int  nameSpace;
    char dirname[9];
} nw_filename_tests_t;

#define KNOWN_NW_FILENAME_TESTS 5

static const nw_filename_tests_t nw_filename_tests[KNOWN_NW_FILENAME_TESTS] = {
    {DOSNameSpace, "DOS"},
    {LONGNameSpace, "LONG"},
    {MACNameSpace, "MAC"},
    {NFSNameSpace, "NFS"},
    {NTNameSpace, "NT"},
};

/* Creates all the test filenames in the current directory, parsing them in the given name space */
static void nw_create_filenames(int nameSpace)
{
    int  rc, wRc, cRc;
    int  handle;
    int  pos;
    BYTE oldNameSpace;
    char message[300];

    oldNameSpace = SetCurrentNameSpace((BYTE)nameSpace);

    if(oldNameSpace == 255)
    {
        log_write("\tError %d setting the name space.\n", errno);
        return;
    }

    for(pos = 0; filenames[pos]; pos++)
    {
        rc  = 0;
        wRc = 0;
        cRc = 0;

        handle = open(filenames[pos], NW_CREATE_FLAGS, NW_CREATE_MODE);

        if(handle < 0)
            rc = errno;
        else
        {
            memset(message, 0, sizeof(message));
            sprintf(message, FILENAME_FORMAT, filenames[pos]);
            wRc = NwWriteString(handle, message);
            cRc = close(handle) ? errno : 0;
        }

        log_write("\tFile name = \"%s\", rc = %d, wRc = %d, cRc = %d\n", filenames[pos], rc, wRc, cRc);
    }

    SetCurrentNameSpace(oldNameSpace);
}

void Filenames(const char* path)
{
    int                             i;
    int                             rc;
    _nw_use_accurate_case_for_paths nw_use_accurate_case_for_paths;

    if(NwEnterWorkingDirectory(path, "FILENAME")) return;

    /* Without this CLIB uppercases the names created in name spaces other than DOS */
    nw_use_accurate_case_for_paths =
        (_nw_use_accurate_case_for_paths)ImportSymbol((int)GetNLMHandle(), "UseAccurateCaseForPaths");

    if(nw_use_accurate_case_for_paths != NULL) nw_use_accurate_case_for_paths(1);
    else
        log_write("CLIB cannot keep the case of filenames, they will be uppercased in all name spaces.\n");

    for(i = 0; i < KNOWN_NW_FILENAME_TESTS; i++)
    {
        if(!NwIsNameSpaceLoaded(".", nw_filename_tests[i].nameSpace))
        {
            log_write("%s name space is not loaded on this volume, skipping.\n",
                      NwNameSpaceName(nw_filename_tests[i].nameSpace));
            continue;
        }

        /* The directories are created in the DOS name space, so every name space can enter them */
        rc = mkdir(nw_filename_tests[i].dirname);

        if(!rc) rc = chdir(nw_filename_tests[i].dirname);

        if(rc)
        {
            log_write("Error %d creating directory for the %s name space.\n",
                      errno,
                      NwNameSpaceName(nw_filename_tests[i].nameSpace));
            continue;
        }

        log_write("Creating files with different filenames in the %s name space.\n",
                  NwNameSpaceName(nw_filename_tests[i].nameSpace));

        nw_create_filenames(nw_filename_tests[i].nameSpace);

        chdir("..");
    }

    if(nw_use_accurate_case_for_paths != NULL)
    {
        nw_use_accurate_case_for_paths(0);
        UnimportSymbol((int)GetNLMHandle(), "UseAccurateCaseForPaths");
    }
}
