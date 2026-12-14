#pragma once

#include <stdint.h>

#include "ui/CityUndoLive.h"
#include "scenario/PlayerRecord.h"

typedef struct YardImportContext {
    const BuildingTypeRecord *buildings;
    const BuildingStorageRecord *storages;   /* 0x007900B8, read by 0x0045B230 */
    const CityRecord *players;                         /* 0x00EA1870 */
    const uint32_t *currentPlayer;                 /* 0x00EAAC28 */
    const int32_t *importLimits;                   /* 0x00775810, by resource */
} YardImportContext;

/* Complete typed C translation of Pharaoh.exe 0x004454D0: how many loads
   (of 100 units) of `resource` a storage yard can still import, limited by
   its free space (3200 minus the loads in its 8 parts), the trade quota
   (status 1: quota WORD +0x286E * 100) or the import limit, against the
   amount already traded this year (player DWORD +0x48F0). */
int32_t YardImportCapacity(const YardImportContext *c, int32_t yard,
    int32_t resource, int32_t amount);
