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

/* Attributes that can be set by ChangeDirectoryEntry, all others are kept */
#define NW_ATTR_MASK                                                                                                   \
    (_A_RDONLY | _A_HIDDEN | _A_SYSTEM | _A_EXECUTE | _A_ARCH | _A_SHARE | _A_NO_SUBALLOC | _A_TRANS | _A_READAUD |    \
     _A_WRITAUD | _A_IMMPURG | _A_NORENAM | _A_NODELET | _A_NOCOPY | _A_DONT_MIGRATE | _A_IMMEDIATE_COMPRESS |         \
     _A_DONT_COMPRESS)

typedef struct
{
    char          filename[9];
    char          contents[170];
    char          description[63];
    unsigned long attr;
} nw_attr_tests_t;

#define KNOWN_NW_FILE_ATTRS 24

static const nw_attr_tests_t nw_file_attrs[KNOWN_NW_FILE_ATTRS] = {
    {"NONE", "This file has no attribute set.\n", "File with no attributes", _A_NORMAL},
    {"ARCHIVE", "This file has the archived attribute set.\n", "File with archived attribute", _A_ARCH},
    {"SYSTEM", "This file has the system attribute set.\n", "File with system attribute", _A_SYSTEM},
    {"HIDDEN", "This file has the hidden attribute set.\n", "File with hidden attribute", _A_HIDDEN},
    {"READONLY", "This file has the read-only attribute set.\n", "File with read-only attribute", _A_RDONLY},
    {"EXECONLY", "This file has the execute-only attribute set.\n", "File with execute-only attribute", _A_EXECUTE},
    {"SHAREABL", "This file has the shareable attribute set.\n", "File with shareable attribute", _A_SHARE},
    {"TRANSACT", "This file has the transactional attribute set.\n", "File with transactional attribute", _A_TRANS},
    {"READAUD", "This file has the read audit attribute set.\n", "File with read audit attribute", _A_READAUD},
    {"WRITEAUD", "This file has the write audit attribute set.\n", "File with write audit attribute", _A_WRITAUD},
    {"IMMPURGE", "This file has the purge attribute set.\n", "File with purge attribute", _A_IMMPURG},
    {"NORENAME",
     "This file has the rename inhibit attribute set.\n",
     "File with rename inhibit attribute",
     _A_NORENAM},
    {"NODELETE",
     "This file has the delete inhibit attribute set.\n",
     "File with delete inhibit attribute",
     _A_NODELET},
    {"NOCOPY", "This file has the copy inhibit attribute set.\n", "File with copy inhibit attribute", _A_NOCOPY},
    {"NOSUBALL",
     "This file has the don't suballocate attribute set.\n",
     "File with don't suballocate attribute",
     _A_NO_SUBALLOC},
    {"DONTMIGR",
     "This file has the don't migrate attribute set.\n",
     "File with don't migrate attribute",
     _A_DONT_MIGRATE},
    {"IMMCOMPR",
     "This file has the immediate compress attribute set.\n",
     "File with immediate compress attribute",
     _A_IMMEDIATE_COMPRESS},
    {"DONTCOMP",
     "This file has the don't compress attribute set.\n",
     "File with don't compress attribute",
     _A_DONT_COMPRESS},
    {"HIDDREAD",
     "This file has the hidden attribute set.\n"
     "This file has the read-only attribute set.\n",
     "File with hidden, read-only attributes",
     _A_HIDDEN | _A_RDONLY},
    {"SYSTREAD",
     "This file has the system attribute set.\n"
     "This file has the read-only attribute set.\n",
     "File with system, read-only attributes",
     _A_SYSTEM | _A_RDONLY},
    {"SYSTHIDD",
     "This file has the system attribute set.\n"
     "This file has the hidden attribute set.\n",
     "File with system, hidden attributes",
     _A_SYSTEM | _A_HIDDEN},
    {"SYHIRE",
     "This file has the system attribute set.\n"
     "This file has the hidden attribute set.\n"
     "This file has the read-only attribute set.\n",
     "File with system, hidden, read-only attributes",
     _A_SYSTEM | _A_HIDDEN | _A_RDONLY},
    {"RDSHARE",
     "This file has the read-only attribute set.\n"
     "This file has the shareable attribute set.\n",
     "File with read-only, shareable attributes",
     _A_RDONLY | _A_SHARE},
    {"INHIBITS",
     "This file has the rename inhibit attribute set.\n"
     "This file has the delete inhibit attribute set.\n"
     "This file has the copy inhibit attribute set.\n",
     "File with rename, delete and copy inhibit attributes",
     _A_NORENAM | _A_NODELET | _A_NOCOPY},
};

#define KNOWN_NW_DIR_ATTRS 7

static const nw_attr_tests_t nw_dir_attrs[KNOWN_NW_DIR_ATTRS] = {
    {"DIRHIDD", "", "Directory with hidden attribute", _A_HIDDEN},
    {"DIRSYST", "", "Directory with system attribute", _A_SYSTEM},
    {"DIRPURGE", "", "Directory with purge attribute", _A_IMMPURG},
    {"DIRNOREN", "", "Directory with rename inhibit attribute", _A_NORENAM},
    {"DIRNODEL", "", "Directory with delete inhibit attribute", _A_NODELET},
    {"DIRNOMIG", "", "Directory with don't migrate attribute", _A_DONT_MIGRATE},
    {"DIRNOCMP", "", "Directory with don't compress attribute", _A_DONT_COMPRESS},
};

static int nw_set_attributes(const char* name, unsigned long attr)
{
    struct ModifyStructure modify;

    memset(&modify, 0, sizeof(modify));
    modify.MFileAttributes     = attr;
    modify.MFileAttributesMask = NW_ATTR_MASK;

    return ChangeDirectoryEntry(name, &modify, MFileAttributesBit, 0);
}

void FileAttributes(const char* path)
{
    int rc, wRc, cRc, aRc;
    int handle;
    int i;

    if(NwEnterWorkingDirectory(path, "ATTRS")) return;

    log_write("Creating attributes files.\n");

    for(i = 0; i < KNOWN_NW_FILE_ATTRS; i++)
    {
        rc  = 0;
        wRc = 0;
        cRc = 0;
        aRc = 0;

        handle = open(nw_file_attrs[i].filename, NW_CREATE_FLAGS, NW_CREATE_MODE);

        if(handle < 0)
            rc = errno;
        else
        {
            wRc = NwWriteString(handle, nw_file_attrs[i].contents);
            cRc = close(handle) ? errno : 0;
            aRc = nw_set_attributes(nw_file_attrs[i].filename, nw_file_attrs[i].attr);
        }

        log_write("\t%s: name = \"%s\", rc = %d, wRc = %d, cRc = %d, aRc = %d\n",
                  nw_file_attrs[i].description,
                  nw_file_attrs[i].filename,
                  rc,
                  wRc,
                  cRc,
                  aRc);
    }

    log_write("Creating attributes directories.\n");

    for(i = 0; i < KNOWN_NW_DIR_ATTRS; i++)
    {
        aRc = 0;
        rc  = mkdir(nw_dir_attrs[i].filename) ? errno : 0;

        if(!rc) aRc = nw_set_attributes(nw_dir_attrs[i].filename, nw_dir_attrs[i].attr);

        log_write("\t%s: name = \"%s\", rc = %d, aRc = %d\n",
                  nw_dir_attrs[i].description,
                  nw_dir_attrs[i].filename,
                  rc,
                  aRc);
    }
}
