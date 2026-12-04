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

#ifndef AARU_FSTESTER_SETTER_SRC_RISCOS_ROTIME_H_
#define AARU_FSTESTER_SETTER_SRC_RISCOS_ROTIME_H_

#define DATETIME_FORMAT "This file is dated %s for %s\n"

/* RISC OS time stamps are 5 byte counts of centiseconds since 1900/01/01 00:00:00. In a typed file the high byte
   is the low byte of the load address and the low 4 bytes are the execution address. */
typedef struct
{
    char          filename[9];
    unsigned char high;
    unsigned int  low;
    char          date[24];
    char          definition[40];
} riscos_time_tests_t;

#define KNOWN_RISCOS_TIMES 6

static const riscos_time_tests_t riscos_times[KNOWN_RISCOS_TIMES] = {
    {"MINTIME", 0x00, 0x00000000, "1900/01/01 00:00:00.00", "minimum RISC OS time"},
    {"MAXTIME", 0xFF, 0xFFFFFFFF, "2248/06/03 06:57:57.75", "maximum RISC OS time"},
    {"Y1970", 0x33, 0x6E996A00, "1970/01/01 00:00:00.00", "UNIX epoch"},
    {"Y1999", 0x49, 0x7947C79C, "1999/12/31 23:59:59.00", "end of 20th century"},
    {"Y2KTIME", 0x49, 0x7947C800, "2000/01/01 00:00:00.00", "Y2K"},
    {"Y2038", 0x65, 0x6E996A00, "2038/01/19 03:14:08.00", "32-bit UNIX time overflow"},
};

#endif
