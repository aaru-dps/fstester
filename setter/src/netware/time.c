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

#include <nwdir.h>

#include "../include/defs.h"
#include "../log.h"
#include "netware.h"

#define DATETIME_FORMAT "This file is dated %04d/%02d/%02d %02d:%02d:%02d for %s\n"

#define YEAR(t) ((((t) & 0xFE00) >> 9) + 1980)
#define MONTH(t) (((t) & 0x01E0) >> 5)
#define DAY(t) ((t) & 0x001F)
#define HOUR(t) (((t) & 0xF800) >> 11)
#define MINUTE(t) (((t) & 0x07E0) >> 5)
#define SECOND(t) (((t) & 0x001F) << 1)

#define MAX_TIME 0xBF7D
#define MAX_DATE 0xFF9F
#define Y1K_DATE 0x2621
#define Y2K_DATE 0x2821
#define MIN_DATE 0x0021

/* Which timestamp of the directory entry is set */
#define NW_TIME_CREATION 0
#define NW_TIME_UPDATE 1
#define NW_TIME_ACCESS 2
#define NW_TIME_ARCHIVE 3

typedef struct
{
    char           filename[9];
    unsigned short date;
    unsigned short time;
    int            which;
    char           definition[13];
} nw_time_tests_t;

#define KNOWN_NW_TIMES 16

/* NetWare only keeps the date of the last access, so its time is always 0 */
static const nw_time_tests_t nw_times[KNOWN_NW_TIMES] = {
    {"MAXCTIME", MAX_DATE, MAX_TIME, NW_TIME_CREATION, "creation"},
    {"MINCTIME", MIN_DATE, 0, NW_TIME_CREATION, "creation"},
    {"Y19CTIME", Y1K_DATE, MAX_TIME, NW_TIME_CREATION, "creation"},
    {"Y2KCTIME", Y2K_DATE, MAX_TIME, NW_TIME_CREATION, "creation"},
    {"MAXWTIME", MAX_DATE, MAX_TIME, NW_TIME_UPDATE, "last written"},
    {"MINWTIME", MIN_DATE, 0, NW_TIME_UPDATE, "last written"},
    {"Y19WTIME", Y1K_DATE, MAX_TIME, NW_TIME_UPDATE, "last written"},
    {"Y2KWTIME", Y2K_DATE, MAX_TIME, NW_TIME_UPDATE, "last written"},
    {"MAXATIME", MAX_DATE, 0, NW_TIME_ACCESS, "last access"},
    {"MINATIME", MIN_DATE, 0, NW_TIME_ACCESS, "last access"},
    {"Y19ATIME", Y1K_DATE, 0, NW_TIME_ACCESS, "last access"},
    {"Y2KATIME", Y2K_DATE, 0, NW_TIME_ACCESS, "last access"},
    {"MAXBTIME", MAX_DATE, MAX_TIME, NW_TIME_ARCHIVE, "last backup"},
    {"MINBTIME", MIN_DATE, 0, NW_TIME_ARCHIVE, "last backup"},
    {"Y19BTIME", Y1K_DATE, MAX_TIME, NW_TIME_ARCHIVE, "last backup"},
    {"Y2KBTIME", Y2K_DATE, MAX_TIME, NW_TIME_ARCHIVE, "last backup"},
};

static int nw_set_time(const char* name, const nw_time_tests_t* test)
{
    struct ModifyStructure modify;
    LONG                   bits = 0;

    memset(&modify, 0, sizeof(modify));

    switch(test->which)
    {
        case NW_TIME_CREATION:
            modify.MCreateDate = test->date;
            modify.MCreateTime = test->time;
            bits               = MCreateDateBit | MCreateTimeBit;
            break;
        case NW_TIME_UPDATE:
            modify.MLastUpdatedDate = test->date;
            modify.MLastUpdatedTime = test->time;
            bits                    = MLastUpdatedDateBit | MLastUpdatedTimeBit;
            break;
        case NW_TIME_ACCESS:
            modify.MLastAccessedDate = test->date;
            bits                     = MLastAccessedDateBit;
            break;
        case NW_TIME_ARCHIVE:
            modify.MLastArchivedDate = test->date;
            modify.MLastArchivedTime = test->time;
            bits                     = MLastArchivedDateBit | MLastArchivedTimeBit;
            break;
    }

    return ChangeDirectoryEntry(name, &modify, bits, 0);
}

void Timestamps(const char* path)
{
    int  rc, wRc, cRc, tRc;
    int  handle;
    int  i;
    char message[300];

    if(NwEnterWorkingDirectory(path, "TIMES")) return;

    log_write("Creating timestamped files.\n");

    for(i = 0; i < KNOWN_NW_TIMES; i++)
    {
        rc  = 0;
        wRc = 0;
        cRc = 0;
        tRc = 0;

        handle = open(nw_times[i].filename, NW_CREATE_FLAGS, NW_CREATE_MODE);

        if(handle < 0)
            rc = errno;
        else
        {
            memset(message, 0, sizeof(message));
            sprintf(message,
                    DATETIME_FORMAT,
                    YEAR(nw_times[i].date),
                    MONTH(nw_times[i].date),
                    DAY(nw_times[i].date),
                    HOUR(nw_times[i].time),
                    MINUTE(nw_times[i].time),
                    SECOND(nw_times[i].time),
                    nw_times[i].definition);
            wRc = NwWriteString(handle, message);
            cRc = close(handle) ? errno : 0;

            /* Set after closing, otherwise closing updates the timestamps */
            tRc = nw_set_time(nw_times[i].filename, &nw_times[i]);
        }

        log_write("\tFile name = \"%s\", rc = %d, wRc = %d, cRc = %d, tRc = %d\n",
                  nw_times[i].filename,
                  rc,
                  wRc,
                  cRc,
                  tRc);
    }
}
