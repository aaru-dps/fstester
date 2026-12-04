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

#ifndef AARU_FSTESTER_SETTER_SRC_RISCOS_XATTR_H_
#define AARU_FSTESTER_SETTER_SRC_RISCOS_XATTR_H_

/* RISC OS has no extended attributes, its per-file metadata is the file type, or the load and execution addresses
   for untyped files. filetype is -1 for untyped files. */
typedef struct
{
    char         filename[9];
    char         description[60];
    int          filetype;
    unsigned int load;
    unsigned int exec;
} riscos_type_tests_t;

#define KNOWN_RISCOS_TYPES 12

static const riscos_type_tests_t riscos_types[KNOWN_RISCOS_TYPES] = {
    {"TEXT", "File with type &FFF (Text)", 0xFFF, 0, 0},
    {"DATA", "File with type &FFD (Data)", 0xFFD, 0, 0},
    {"COMMAND", "File with type &FFE (Command)", 0xFFE, 0, 0},
    {"BASIC", "File with type &FFB (BASIC)", 0xFFB, 0, 0},
    {"MODULE", "File with type &FFA (Module)", 0xFFA, 0, 0},
    {"SPRITE", "File with type &FF9 (Sprite)", 0xFF9, 0, 0},
    {"ABSOLUTE", "File with type &FF8 (Absolute)", 0xFF8, 0, 0},
    {"OBEY", "File with type &FEB (Obey)", 0xFEB, 0, 0},
    {"DOS", "File with type &FE4 (DOS)", 0xFE4, 0, 0},
    {"TYPE000", "File with type &000", 0x000, 0, 0},
    {"UNTYPED", "Untyped file, load &00008000, exec &00008000", -1, 0x00008000, 0x00008000},
    {"UNTYPED2", "Untyped file, load &12345678, exec &9ABCDEF0", -1, 0x12345678, 0x9ABCDEF0},
};

#endif
