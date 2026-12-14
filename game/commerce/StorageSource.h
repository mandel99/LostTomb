#pragma once

#include <stddef.h>
#include <stdint.h>

#include "building/TypeQueries.h"
#include "map/NativeLeafQueries.h"
#include "scenario/PlayerRecord.h"

/* Storage slot records, stride 0xC4, viewed from 0x007900BC so that slot i
   holds its building WORD at +0 (0x007900BC + i * 0xC4), the in-use BYTE at +4
   (the 0x007900C0 view used elsewhere) and per-resource states at +6. */
typedef struct StorageSourceSlot {
    int16_t buildingId;
    uint8_t reserved[2];
    uint8_t inUse;
    uint8_t reserved2;
    uint8_t resourceState[0x24];   /* 2 = not accepted/getting */
    uint8_t reserved3[6];
    int16_t acceptAmount[36];
    int16_t getAmount[36];
    uint8_t reserved4[4];
} StorageSourceSlot;
_Static_assert(sizeof(StorageSourceSlot) == 0xc4 &&
    offsetof(StorageSourceSlot, inUse) == 4 &&
    offsetof(StorageSourceSlot, resourceState) == 6 &&
    offsetof(StorageSourceSlot, getAmount) == 0x78, "native storage slot view");

typedef struct StorageSourceContext {
    const BuildingTypeRecord *buildings;
    const StorageSourceSlot *slots;     /* 0x007900BC */
    const int32_t *slotCount;                 /* 0x0078D788 */
    const CityRecord *players;                    /* 0x00EA1870 */
    const uint32_t *currentPlayer;
    const WaterTargetContext *distance; /* 0x0045DC50 */
    int32_t *resultX, *resultY;              /* 0x00D3B4E4/0x00D3B4E0 */
} StorageSourceContext;

/* Complete typed C translation of Pharaoh.exe 0x0045BB50: nearest yard or
   granary holding `resource` for `buildingId`, result tile in resultX/y. */
int32_t StorageFindSource(StorageSourceContext *c, int32_t buildingId,
    int32_t resource, int8_t requireStock);
