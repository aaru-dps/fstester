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

#include <nwenvrn.h>

#include "../include/defs.h"
#include "../log.h"
#include "netware.h"

void GetOsInfo(void)
{
    FILE_SERV_INFO info;
    char           companyName[80];
    char           revision[80];
    char           revisionDate[24];
    char           copyrightNotice[80];
    int            ret;

    memset(&info, 0, sizeof(info));
    ret = GetServerInformation(sizeof(info), &info);

    if(ret)
        log_write("Error %d querying server information.\n", ret);
    else
    {
        log_write("OS information:\n");
        log_write("\tServer name: %s\n", info.serverName);
        log_write("\tNetWare version: %d.%02d\n", info.netwareVersion, info.netwareSubVersion);
        log_write("\tRevision level: %d\n", info.revisionLevel);
        log_write("\tSFT level: %d\n", info.SFTLevel);
        log_write("\tTTS level: %d\n", info.TTSLevel);
        log_write("\tMaximum volumes: %u\n", info.maxVolumesSupported);
        log_write("\tCLIB version: %d.%02d revision %d\n",
                  info.CLibMajorVersion,
                  info.CLibMinorVersion,
                  info.CLibRevision);
    }

    memset(companyName, 0, sizeof(companyName));
    memset(revision, 0, sizeof(revision));
    memset(revisionDate, 0, sizeof(revisionDate));
    memset(copyrightNotice, 0, sizeof(copyrightNotice));
    ret = GetFileServerDescriptionStrings(companyName, revision, revisionDate, copyrightNotice);

    if(ret)
        log_write("Error %d querying server description.\n", ret);
    else
    {
        log_write("\tCompany: %s\n", companyName);
        log_write("\tRevision: %s\n", revision);
        log_write("\tRevision date: %s\n", revisionDate);
        log_write("\tCopyright: %s\n", copyrightNotice);
    }

    log_write("\n");
}
