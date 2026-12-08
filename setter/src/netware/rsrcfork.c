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

#include <nwfileng.h>

#include "../include/defs.h"
#include "../log.h"
#include "netware.h"

/* Same resource forks as the Mac OS X version, so they can be compared */
#include "../unix/darwin/rsrcfork.h"

typedef struct
{
    char                 filename[9];
    const char*          dataFork;
    const unsigned char* resourceFork;
    size_t               resourceForkSize;
    const char*          description;
} nw_rsrc_tests_t;

/* Creates a file with a data fork and a resource fork, the latter in the Macintosh resource fork data stream */
static void nw_create_resource_fork(const nw_rsrc_tests_t* test)
{
    int handle;
    int rc = 0, wRc = 0, cRc = 0, rRc = 0;

    handle = open(test->filename, NW_CREATE_FLAGS, NW_CREATE_MODE);

    if(handle < 0)
        rc = errno;
    else
    {
        wRc = NwWriteString(handle, test->dataFork);
        cRc = close(handle) ? errno : 0;

        if(!wRc && !cRc)
        {
            /* The file already exists, and O_CREAT makes FEsopen fail with EEXIST even for an empty stream */
            handle = FEsopen(test->filename, O_RDWR | O_BINARY, SH_DENYNO, NW_CREATE_MODE, 0,
                             MACResourceForkDataStream);

            if(handle < 0)
                rRc = errno;
            else
            {
                if(write(handle, test->resourceFork, test->resourceForkSize) != (int)test->resourceForkSize)
                    rRc = errno ? errno : -1;

                cRc = close(handle) ? errno : 0;
            }
        }
    }

    log_write("\t%s: name = \"%s\", rc = %d, wRc = %d, cRc = %d, rRc = %d\n",
              test->description,
              test->filename,
              rc,
              wRc,
              cRc,
              rRc);
}

void ResourceFork(const char* path)
{
    nw_rsrc_tests_t tests[4];
    int             i;

    if(!NwIsNameSpaceLoaded(path, MACNameSpace))
    {
        log_write("Macintosh name space is not loaded on this volume, cannot create resource forks.\n");
        return;
    }

    if(NwEnterWorkingDirectory(path, "RSRC")) return;

    /* Filled at run time as C90 does not allow non-constant initializers */
    strcpy(tests[0].filename, "ICNS");
    tests[0].dataFork         = icnsText;
    tests[0].resourceFork     = icnsData;
    tests[0].resourceForkSize = sizeof(icnsData);
    tests[0].description      = "File with an icon in the resource fork";

    strcpy(tests[1].filename, "PICT");
    tests[1].dataFork         = pictText;
    tests[1].resourceFork     = pictData;
    tests[1].resourceForkSize = sizeof(pictData);
    tests[1].description      = "File with a picture in the resource fork";

    strcpy(tests[2].filename, "VERSION");
    tests[2].dataFork         = versText;
    tests[2].resourceFork     = versData;
    tests[2].resourceForkSize = sizeof(versData);
    tests[2].description      = "File with a version in the resource fork";

    strcpy(tests[3].filename, "ALL");
    tests[3].dataFork         = rsrcText;
    tests[3].resourceFork     = rsrcData;
    tests[3].resourceForkSize = sizeof(rsrcData);
    tests[3].description      = "File with an icon, a version and a picture in the resource fork";

    log_write("Creating resource forks.\n");

    for(i = 0; i < 4; i++) nw_create_resource_fork(&tests[i]);
}
