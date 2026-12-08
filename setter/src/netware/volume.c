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

#include <nwadv.h>
#include <nwdir.h>
#include <nwnspace.h>
#include <nwthread.h>

#include "../include/defs.h"
#include "../log.h"
#include "netware.h"

/* NWGetExtendedVolumeInfo only exists on NetWare 4.x and later, so it is resolved at run time,
 * otherwise NetWare 3.x would refuse to load the NLM */
typedef int (*_nw_get_extended_volume_info)(int volNumber, char* volName, NWVolExtendedInfo* volInfo);

static const char* nw_namespace_names[] = {"DOS", "Macintosh", "NFS", "FTAM", "LONG (OS/2)", "NT"};

const char* NwNameSpaceName(int nameSpace)
{
    if(nameSpace < 0 || nameSpace >= (int)(sizeof(nw_namespace_names) / sizeof(nw_namespace_names[0])))
        return "Unknown";

    return nw_namespace_names[nameSpace];
}

int NwWriteString(int handle, const char* text)
{
    size_t len = strlen(text);

    if(write(handle, text, len) != (int)len) return errno ? errno : -1;

    return 0;
}

int NwEnterWorkingDirectory(const char* path, const char* dirname)
{
    int ret;

    ret = chdir(path);

    if(ret)
    {
        log_write("Error %d changing to specified path.\n", errno);
        return -1;
    }

    ret = mkdir(dirname);

    if(ret)
    {
        log_write("Error %d creating working directory.\n", errno);
        return -1;
    }

    ret = chdir(dirname);

    if(ret)
    {
        log_write("Error %d changing to working directory.\n", errno);
        return -1;
    }

    return 0;
}

/* Copies the volume component of a NetWare path ([SERVER/]VOLUME:[PATH]) */
static int nw_get_volume_name(const char* path, char* volume, size_t size)
{
    const char* colon;
    const char* start;
    const char* p;
    size_t      len;

    colon = strchr(path, ':');

    if(colon == NULL) return -1;

    start = path;

    for(p = path; p < colon; p++)
        if(*p == '/' || *p == '\\') start = p + 1;

    len = (size_t)(colon - start);

    if(len == 0 || len >= size) return -1;

    memcpy(volume, start, len);
    volume[len] = 0;

    return 0;
}

int NwGetVolumeNumber(const char* path)
{
    char  volume[_MAX_VOLUME + 1];
    char* cwd;
    int   volNumber = -1;
    int   ret;

    ret = nw_get_volume_name(path, volume, sizeof(volume));

    /* A relative path, so use the current working directory volume */
    if(ret)
    {
        cwd = getcwd(NULL, _MAX_PATH + 1);

        if(cwd == NULL) return -1;

        ret = nw_get_volume_name(cwd, volume, sizeof(volume));
        free(cwd);

        if(ret) return -1;
    }

    if(GetVolumeNumber(volume, &volNumber)) return -1;

    return volNumber;
}

int NwIsNameSpaceLoaded(const char* path, int nameSpace)
{
    BYTE list[256];
    WORD listSize = 0;
    int  volNumber;
    WORD i;

    volNumber = NwGetVolumeNumber(path);

    if(volNumber < 0) return 0;

    if(NWGetNSLoadedList((BYTE)volNumber, sizeof(list), list, &listSize)) return 0;

    for(i = 0; i < listSize; i++)
        if(list[i] == nameSpace) return 1;

    return 0;
}

void GetVolumeInfo(const char* path, size_t* clusterSize)
{
    int                          volNumber;
    int                          ret;
    VOLUME_INFO                  volInfo;
    NWVolExtendedInfo            extInfo;
    _nw_get_extended_volume_info nw_get_extended_volume_info;
    char                         volName[_MAX_VOLUME + 1];
    BYTE                         list[256];
    WORD                         listSize = 0;
    WORD                         i;
    unsigned long                blockSize;

    *clusterSize = 0;

    log_write("Volume information:\n");
    log_write("\tPath: %s\n", path);

    volNumber = NwGetVolumeNumber(path);

    if(volNumber < 0)
    {
        log_write("Error %d getting volume number, not continuing.\n", errno);
        return;
    }

    log_write("\tVolume number: %d\n", volNumber);

    memset(&volInfo, 0, sizeof(volInfo));
    ret = GetVolumeStatistics(0, (BYTE)volNumber, sizeof(volInfo), &volInfo);

    if(ret)
        log_write("Error %d querying volume statistics.\n", ret);
    else
    {
        blockSize = (unsigned long)volInfo.sectorsPerBlock * BYTES_PER_SECTOR;

        log_write("\tVolume name: %s\n", volInfo.volumeName);
        log_write("\tBytes per sector: %d\n", BYTES_PER_SECTOR);
        log_write("\tSectors per block: %u (%lu bytes)\n", volInfo.sectorsPerBlock, blockSize);
        log_write("\tBlocks: %lu (%lu bytes)\n",
                  (unsigned long)volInfo.totalBlocks,
                  (unsigned long)volInfo.totalBlocks * blockSize);
        log_write("\tFree blocks: %lu (%lu bytes)\n",
                  (unsigned long)volInfo.availableBlocks,
                  (unsigned long)volInfo.availableBlocks * blockSize);
        log_write("\tPurgeable blocks: %lu\n", (unsigned long)volInfo.purgableBlocks);
        log_write("\tNot yet purgeable blocks: %lu\n", (unsigned long)volInfo.notYetPurgableBlocks);
        log_write("\tDirectory entries: %lu\n", (unsigned long)volInfo.totalDirectorySlots);
        log_write("\tFree directory entries: %lu\n", (unsigned long)volInfo.availableDirectorySlots);
        log_write("\tHashed: %s\n", volInfo.isHashing ? "yes" : "no");
        log_write("\tRemovable: %s\n", volInfo.isRemovable ? "yes" : "no");
        log_write("\tMounted: %s\n", volInfo.isMounted ? "yes" : "no");

        *clusterSize = (size_t)blockSize;
    }

    nw_get_extended_volume_info =
        (_nw_get_extended_volume_info)ImportSymbol((int)GetNLMHandle(), "NWGetExtendedVolumeInfo");

    if(nw_get_extended_volume_info != NULL)
    {
        memset(&extInfo, 0, sizeof(extInfo));
        memset(volName, 0, sizeof(volName));
        ret = nw_get_extended_volume_info(volNumber, volName, &extInfo);

        if(ret)
            log_write("Error %d querying extended volume information.\n", ret);
        else
        {
            log_write("\tVolume type: %lu\n", (unsigned long)extInfo.volType);
            log_write("\tSector size: %lu\n", (unsigned long)extInfo.sectorSize);
            log_write("\tSectors per cluster: %lu (%lu bytes)\n",
                      (unsigned long)extInfo.sectorsPerCluster,
                      (unsigned long)(extInfo.sectorsPerCluster * extInfo.sectorSize));
            log_write("\tClusters: %lu\n", (unsigned long)extInfo.volSizeInClusters);
            log_write("\tFree clusters: %lu\n", (unsigned long)extInfo.freeClusters);
            log_write("\tSuballocation: %s\n", extInfo.statusFlag & NWSubAllocEnabledBit ? "enabled" : "disabled");
            log_write("\tCompression: %s\n", extInfo.statusFlag & NWCompressionEnabledBit ? "enabled" : "disabled");
            log_write("\tMigration: %s\n", extInfo.statusFlag & NWMigrationEnabledBit ? "enabled" : "disabled");
            log_write("\tAuditing: %s\n", extInfo.statusFlag & NWAuditingEnabledBit ? "enabled" : "disabled");
            log_write("\tRead-only: %s\n", extInfo.statusFlag & NWReadOnlyEnabledBit ? "yes" : "no");
            log_write("\tData streams: %lu\n", (unsigned long)extInfo.numDataStreams);
            log_write("\tDirectory entries: %lu\n", (unsigned long)extInfo.totalDirEntries);
            log_write("\tExtended attributes: %lu\n", (unsigned long)extInfo.extAttrsDefined);

            if(extInfo.sectorsPerCluster && extInfo.sectorSize)
                *clusterSize = (size_t)(extInfo.sectorsPerCluster * extInfo.sectorSize);
        }

        UnimportSymbol((int)GetNLMHandle(), "NWGetExtendedVolumeInfo");
    }

    ret = NWGetNSLoadedList((BYTE)volNumber, sizeof(list), list, &listSize);

    if(ret)
        log_write("Error %d querying loaded name spaces.\n", ret);
    else
    {
        log_write("\tName spaces:");

        for(i = 0; i < listSize; i++) log_write(" %s", NwNameSpaceName(list[i]));

        log_write("\n");
    }
}
