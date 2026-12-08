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

#ifndef AARU_FSTESTER_SETTER_SRC_MACOS_H
#define AARU_FSTESTER_SETTER_SRC_MACOS_H

// Things not included in Retro68
#if defined(HAVE_MULTIVERSE_H)
#include "retro68.h"
#endif

#if !defined(FOUR_CHAR_CODE)
#if __option(enumsalwaysint) && __option(ANSI_strict)
#define FOUR_CHAR_CODE(x) ((long)x)
#else
#define FOUR_CHAR_CODE(x) (x)
#endif
#endif

enum
{
    gestaltMacOSCompatibilityBoxAttr = FOUR_CHAR_CODE('bbox'),
    ostAaru                          = FOUR_CHAR_CODE('aaru'),
    ostSimpleText                    = FOUR_CHAR_CODE('ttxt'),
#ifdef __MWERKS__
    ostUnknown = 0x3F3F3F3F,
#else
    ostUnknown = FOUR_CHAR_CODE('????'),
#endif
    rtIcons   = FOUR_CHAR_CODE('icns'),
    rtVersion = FOUR_CHAR_CODE('vers')
};

/* Converts a C path to the Pascal string the File Manager expects. A path without any colon
 * gets one appended, so a bare volume name is taken as a volume and not as a file in the
 * default directory. Needs <string.h>. */
#define MAC_PATH_TO_STR255(pstr, cpath)                                                                                \
    do                                                                                                                 \
    {                                                                                                                  \
        size_t len_ = strlen(cpath);                                                                                   \
        if(len_ > 254) len_ = 254;                                                                                     \
        memcpy((pstr) + 1, (cpath), len_);                                                                             \
        if(memchr((pstr) + 1, ':', len_) == NULL) (pstr)[++len_] = ':';                                                \
        (pstr)[0] = (unsigned char)len_;                                                                               \
    } while(0)

#if defined(__MWERKS__) && __MWERKS__ > 0x2100
#include <MacTypes.h>
#endif

/* CodeWarrior's Universal Interfaces do not define the C99 fixed width types (and old versions have no
 * MacTypes.h at all), so define them unless a stdint.h was already included */
#if defined(__MWERKS__) && !defined(_STDINT_H) && !defined(_STDINT_H_) && !defined(_MSL_STDINT_H) &&             \
    !defined(__STDINT__)
typedef signed char        int8_t;
typedef unsigned char      uint8_t;
typedef short              int16_t;
typedef unsigned short     uint16_t;
typedef long               int32_t;
typedef unsigned long      uint32_t;
typedef long long          int64_t;
typedef unsigned long long uint64_t;
#endif

#if __MWERKS__ <= 0x2100

#define kHasNoINITs (0x0080) /* Files only (Extensions/Control Panels only) */

#if __MWERKS__ <= 0x1800
// Old CodeWarrior C library does not include snprintf()
int snprintf(char* str, size_t size, const char* format, ...);
#endif

#define PBXGetVolInfo(pb, async) ((async) ? PBXGetVolInfoAsync(pb) : PBXGetVolInfoSync(pb))

#elif !defined(__MWERKS__)
#include <MacTypes.h>
#endif

#endif
