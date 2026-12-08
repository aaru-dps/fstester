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

#include <nwextatt.h>

#include "../include/defs.h"
#include "../log.h"
#include "netware.h"

/* Same extended attributes as the Linux version, which stores them as OS/2 FEA2 records */
#include "../unix/linux/xattr.h"

/* Offsets of the typed values inside the FEA2 records, after the header and the name */
#define COMMENTS_EA_KEY ".COMMENTS"
#define COMMENTS_EA_VALUE_OFFSET 18
#define COMMENTS_EA_VALUE_SIZE 51
#define ICON_EA_KEY ".ICON"
#define ICON_EA_VALUE_OFFSET 14
#define ICON_EA_VALUE_SIZE 3502

/* NetWare documents that EA data sizes must be a multiple of this */
#define NW_EA_GRANULARITY 128

/* Writes an EA, retrying padded to the EA granularity if the exact size is refused.
 * Returns 0 or the error, and stores the written size. */
static int nw_write_ea(int eaHandle, const char* key, const unsigned char* value, LONG size, LONG* written)
{
    char* padded;
    LONG  paddedSize;
    int   ret;

    *written = 0;
    ret      = WriteEA(eaHandle, key, (const char*)value, size, 0);

    if(ret == (int)size)
    {
        *written = size;
        return 0;
    }

    paddedSize = ((size + NW_EA_GRANULARITY - 1) / NW_EA_GRANULARITY) * NW_EA_GRANULARITY;
    padded     = malloc(paddedSize);

    if(padded == NULL) return ENOMEM;

    memset(padded, 0, paddedSize);
    memcpy(padded, value, size);
    ret = WriteEA(eaHandle, key, padded, paddedSize, 0);
    free(padded);

    if(ret != (int)paddedSize) return errno ? errno : -1;

    *written = paddedSize;
    return 0;
}

/* Creates a file and writes an EA to it */
static void nw_create_ea_file(const char* filename, const char* contents, const char* key,
                              const unsigned char* value, LONG size)
{
    int  handle;
    int  eaHandle;
    int  rc = 0, wRc = 0, cRc = 0, eRc = 0;
    LONG written = 0;

    handle = open(filename, NW_CREATE_FLAGS, NW_CREATE_MODE);

    if(handle < 0)
        rc = errno;
    else
    {
        wRc = NwWriteString(handle, contents);
        cRc = close(handle) ? errno : 0;

        eaHandle = OpenEA(filename, 0);

        if(eaHandle < 0)
            eRc = errno ? errno : -1;
        else
        {
            eRc = nw_write_ea(eaHandle, key, value, size, &written);
            CloseEA(eaHandle);
        }
    }

    log_write("\tFile with an extended attribute called \"%s\": name = \"%s\", size = %ld, rc = %d, wRc = %d, cRc = "
              "%d, eRc = %d\n",
              key,
              filename,
              (long)written,
              rc,
              wRc,
              cRc,
              eRc);
}

void ExtendedAttributes(const char* path)
{
    if(NwEnterWorkingDirectory(path, "XATTRS")) return;

    log_write("Creating files with extended attributes.\n");

    nw_create_ea_file("COMMENTS",
                      "This file has an extended attribute called \".COMMENTS\" that is 51 bytes long.\n",
                      COMMENTS_EA_KEY,
                      CommentsEA + COMMENTS_EA_VALUE_OFFSET,
                      COMMENTS_EA_VALUE_SIZE);

    nw_create_ea_file("ICON",
                      "This file has an extended attribute called \".ICON\" that is 3502 bytes long.\n",
                      ICON_EA_KEY,
                      IconEA + ICON_EA_VALUE_OFFSET,
                      ICON_EA_VALUE_SIZE);
}
