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

#include <nwbindry.h>
#include <nwdir.h>

#include "../include/defs.h"
#include "../log.h"
#include "netware.h"

/* Who the trustee assignment is for */
#define NW_TRUSTEE_NONE 0
#define NW_TRUSTEE_EVERYONE 1
#define NW_TRUSTEE_SUPERVISOR 2

typedef struct
{
    char          filename[9];
    char          description[80];
    int           isDirectory;
    int           trustee;
    unsigned int  rights;
    int           setMask;
    unsigned int  inheritedRightsMask;
} nw_perms_tests_t;

#define KNOWN_NW_PERMS 14

static const nw_perms_tests_t nw_perms[KNOWN_NW_PERMS] = {
    {"NONE", "File with no trustees", 0, NW_TRUSTEE_NONE, TA_NONE, 0, 0},
    {"EVERYR", "File with EVERYONE trustee with Read rights", 0, NW_TRUSTEE_EVERYONE, TA_READ, 0, 0},
    {"EVERYRF",
     "File with EVERYONE trustee with Read and File Scan rights",
     0,
     NW_TRUSTEE_EVERYONE,
     TA_READ | TA_SEEFILES,
     0,
     0},
    {"EVERYRW",
     "File with EVERYONE trustee with Read and Write rights",
     0,
     NW_TRUSTEE_EVERYONE,
     TA_READ | TA_WRITE,
     0,
     0},
    {"EVERYALL", "File with EVERYONE trustee with all rights", 0, NW_TRUSTEE_EVERYONE, TA_ALL, 0, 0},
    {"SUPERALL", "File with SUPERVISOR trustee with all rights", 0, NW_TRUSTEE_SUPERVISOR, TA_ALL, 0, 0},
    {"IRMNONE", "File with an empty inherited rights mask", 0, NW_TRUSTEE_NONE, TA_NONE, 1, TA_NONE},
    {"IRMRF",
     "File with a Read and File Scan inherited rights mask",
     0,
     NW_TRUSTEE_NONE,
     TA_NONE,
     1,
     TA_READ | TA_SEEFILES},
    {"DEVRF",
     "Directory with EVERYONE trustee with Read and File Scan rights",
     1,
     NW_TRUSTEE_EVERYONE,
     TA_READ | TA_SEEFILES,
     0,
     0},
    {"DEVRWCE",
     "Directory with EVERYONE trustee with Read, Write, Create, Erase rights",
     1,
     NW_TRUSTEE_EVERYONE,
     TA_READ | TA_WRITE | TA_CREATE | TA_DELETE,
     0,
     0},
    {"DEVALL", "Directory with EVERYONE trustee with all rights", 1, NW_TRUSTEE_EVERYONE, TA_ALL, 0, 0},
    {"DSUPALL", "Directory with SUPERVISOR trustee with all rights", 1, NW_TRUSTEE_SUPERVISOR, TA_ALL, 0, 0},
    {"DIRMNONE", "Directory with an empty inherited rights mask", 1, NW_TRUSTEE_NONE, TA_NONE, 1, TA_NONE},
    {"DIRMRF",
     "Directory with EVERYONE trustee and a Read and File Scan inherited rights mask",
     1,
     NW_TRUSTEE_EVERYONE,
     TA_READ | TA_WRITE | TA_CREATE,
     1,
     TA_READ | TA_SEEFILES},
};

void FilePermissions(const char* path)
{
    long everyoneId   = 0;
    long supervisorId = 0;
    long trusteeId;
    int  rc, wRc, cRc, tRc, mRc;
    int  handle;
    int  i;
    char message[300];

    if(GetBinderyObjectID("EVERYONE", OT_USER_GROUP, &everyoneId))
    {
        log_write("Cannot find the EVERYONE group, its trustee assignments will not be created.\n");
        everyoneId = 0;
    }

    if(GetBinderyObjectID("SUPERVISOR", OT_USER, &supervisorId))
    {
        log_write("Cannot find the SUPERVISOR user, its trustee assignments will not be created.\n");
        supervisorId = 0;
    }

    if(NwEnterWorkingDirectory(path, "PERMS")) return;

    log_write("Creating files and directories with trustees.\n");

    for(i = 0; i < KNOWN_NW_PERMS; i++)
    {
        rc  = 0;
        wRc = 0;
        cRc = 0;
        tRc = 0;
        mRc = 0;

        if(nw_perms[i].isDirectory)
            rc = mkdir(nw_perms[i].filename) ? errno : 0;
        else
        {
            handle = open(nw_perms[i].filename, NW_CREATE_FLAGS, NW_CREATE_MODE);

            if(handle < 0)
                rc = errno;
            else
            {
                memset(message, 0, sizeof(message));
                sprintf(message, "%s.\n", nw_perms[i].description);
                wRc = NwWriteString(handle, message);
                cRc = close(handle) ? errno : 0;
            }
        }

        if(!rc)
        {
            switch(nw_perms[i].trustee)
            {
                case NW_TRUSTEE_EVERYONE: trusteeId = everyoneId; break;
                case NW_TRUSTEE_SUPERVISOR: trusteeId = supervisorId; break;
                default: trusteeId = 0; break;
            }

            if(nw_perms[i].trustee != NW_TRUSTEE_NONE)
            {
                if(trusteeId == 0)
                    tRc = -1;
                else
                    tRc = AddTrustee(nw_perms[i].filename, trusteeId, (WORD)nw_perms[i].rights);
            }

            if(nw_perms[i].setMask)
                mRc = ModifyInheritedRightsMask(nw_perms[i].filename, TA_ALL, (WORD)nw_perms[i].inheritedRightsMask);
        }

        log_write("\t%s: name = \"%s\", rc = %d, wRc = %d, cRc = %d, tRc = %d, mRc = %d\n",
                  nw_perms[i].description,
                  nw_perms[i].filename,
                  rc,
                  wRc,
                  cRc,
                  tRc,
                  mRc);
    }
}
