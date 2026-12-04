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

#ifndef AARU_FSTESTER_SETTER_SRC_RISCOS_ATTR_H_
#define AARU_FSTESTER_SETTER_SRC_RISCOS_ATTR_H_

#include "rofs.h"

typedef struct
{
    char filename[9];
    char contents[200];
    char description[70];
    int  attr;
} riscos_attr_tests_t;

#define KNOWN_RISCOS_ATTRS 14

static const riscos_attr_tests_t riscos_attrs[KNOWN_RISCOS_ATTRS] = {
    {"NONE", "This file has no access attribute set.\n", "File with no access attributes", 0},
    {"OWNREAD", "This file is readable by its owner.\n", "File with owner read attribute (R)", RO_ATTR_OWNER_READ},
    {"OWNWRITE", "This file is writable by its owner.\n", "File with owner write attribute (W)", RO_ATTR_OWNER_WRITE},
    {"OWNRW",
     "This file is readable by its owner.\n"
     "This file is writable by its owner.\n",
     "File with owner read and write attributes (WR)",
     RO_ATTR_OWNER_READ | RO_ATTR_OWNER_WRITE},
    {"LOCKED", "This file is locked.\n", "File with locked attribute (L)", RO_ATTR_LOCKED},
    {"LOCKREAD",
     "This file is locked.\n"
     "This file is readable by its owner.\n",
     "File with locked and owner read attributes (LR)",
     RO_ATTR_LOCKED | RO_ATTR_OWNER_READ},
    {"LOCKRW",
     "This file is locked.\n"
     "This file is readable by its owner.\n"
     "This file is writable by its owner.\n",
     "File with locked, owner read and write attributes (LWR)",
     RO_ATTR_LOCKED | RO_ATTR_OWNER_READ | RO_ATTR_OWNER_WRITE},
    {"PUBREAD", "This file is readable by others.\n", "File with public read attribute (r)", RO_ATTR_PUBLIC_READ},
    {"PUBWRITE", "This file is writable by others.\n", "File with public write attribute (w)", RO_ATTR_PUBLIC_WRITE},
    {"PUBRW",
     "This file is readable by others.\n"
     "This file is writable by others.\n",
     "File with public read and write attributes (wr)",
     RO_ATTR_PUBLIC_READ | RO_ATTR_PUBLIC_WRITE},
    {"READALL",
     "This file is readable by its owner.\n"
     "This file is readable by others.\n",
     "File with owner and public read attributes (R/r)",
     RO_ATTR_OWNER_READ | RO_ATTR_PUBLIC_READ},
    {"ALLRW",
     "This file is readable by its owner.\n"
     "This file is writable by its owner.\n"
     "This file is readable by others.\n"
     "This file is writable by others.\n",
     "File with owner and public read and write attributes (WR/wr)",
     RO_ATTR_OWNER_READ | RO_ATTR_OWNER_WRITE | RO_ATTR_PUBLIC_READ | RO_ATTR_PUBLIC_WRITE},
    {"LOCKPUB",
     "This file is locked.\n"
     "This file is readable by others.\n",
     "File with locked and public read attributes (L/r)",
     RO_ATTR_LOCKED | RO_ATTR_PUBLIC_READ},
    {"LOCKALL",
     "This file is locked.\n"
     "This file is readable by its owner.\n"
     "This file is writable by its owner.\n"
     "This file is readable by others.\n"
     "This file is writable by others.\n",
     "File with all attributes (LWR/wr)",
     RO_ATTR_LOCKED | RO_ATTR_OWNER_READ | RO_ATTR_OWNER_WRITE | RO_ATTR_PUBLIC_READ | RO_ATTR_PUBLIC_WRITE},
};

#endif
