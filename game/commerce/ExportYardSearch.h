#pragma once

#include <stdint.h>
#include "scenario/PlayerRecord.h"
#include "building/BuildingRecord.h"
#include "walker/WalkerRecord.h"

typedef struct ExportYardOperations {
    void *userData;
    uint32_t (*canExport)(void *, uint32_t player, int32_t trader, int32_t resource); /* 0x004434E0 */
    int32_t (*storageAmount)(void *, int32_t building, int32_t resource);            /* 0x0045D510 */
    int32_t (*distance)(void *, int32_t x1, int32_t y1, int32_t x2, int32_t y2,
        int32_t region1, int32_t region2);                                            /* 0x0045DC50 */
    int32_t (*roadAccess)(void *, int32_t x, int32_t y, int32_t size);               /* 0x00480180 */
} ExportYardOperations;

typedef struct ExportYardContext {
    const BuildingRecord *buildings;            /* 0x007999D8, stride 0x108, ids 1..3999 */
    CityRecord *players;                    /* 0x00EA1870 */
    const uint32_t *currentPlayer;      /* 0x00EAAC28 */
    int32_t *exportable;                 /* 0x00775780, [1..35] */
    int32_t *roadX, *roadY;            /* 0x00D3B4E4/0x00D3B4E0 */
} ExportYardContext;

/* Complete typed C translation of Pharaoh.exe 0x00445AC0: rotates the
   player's export resource (+0x4494, 1..35) to the next one `trader`
   buys, then picks the storage yard (0x48/0xC1, in `network`) holding at
   least 100 of it with the best 32 - parts-holding-it + distance score.
   EAX is the yard (0 none); the road tile goes to 0x00D3B4E4/0x00D3B4E0. */
int32_t ExportYardSearch(const ExportYardContext *c,
    const ExportYardOperations *o, int32_t x, int32_t y, int32_t trader,
    int32_t region, uint32_t network);

typedef struct ImportYardOperations {
    void *userData;
    uint32_t (*canImport)(void *, uint32_t player, int32_t trader, int32_t resource); /* 0x004435F0 */
    int32_t (*storageAmount)(void *, int32_t building, int32_t resource);            /* 0x0045D510 */
    int32_t (*importCapacity)(void *, int32_t yard, int32_t resource, int32_t amount); /* 0x004454D0 */
    int32_t (*distance)(void *, int32_t x1, int32_t y1, int32_t x2, int32_t y2,
        int32_t region1, int32_t region2);                                            /* 0x0045DC50 */
    int32_t (*roadAccess)(void *, int32_t x, int32_t y, int32_t size);               /* 0x00480180 */
} ImportYardOperations;

typedef struct ImportYardContext {
    const BuildingRecord *buildings;            /* 0x007999D8, stride 0x108, ids 1..3999 */
    CityRecord *players;                    /* 0x00EA1870 */
    const uint32_t *currentPlayer;      /* 0x00EAAC28 */
    const uint8_t *storagePolicies;     /* 0x007900C2, 0xC4 per slot BYTE +0xC1 */
    int32_t *importable;                 /* 0x007756F0, [1..35] */
    int32_t *roadX, *roadY;            /* 0x00D3B4E4/0x00D3B4E0 */
} ImportYardContext;

/* Complete typed C translation of Pharaoh.exe 0x00445670: rotates the
   player's import resource (+0x4490) to the next one `trader` sells, then
   picks the staffed storage yard in `network` that accepts it (policy 0/2
   below the limit, room for 400) with the best score: 32, minus 8 per empty
   part and 4 per part holding it below 400, plus distance. EAX yard or 0. */
int32_t ImportYardSearch(const ImportYardContext *c,
    const ImportYardOperations *o, int32_t x, int32_t y, int32_t trader,
    int32_t region, uint32_t network);

typedef struct TraderYardOperations {
    void *userData;
    uint32_t (*canExport)(void *, uint32_t player, int32_t trader, int32_t resource); /* 0x004434E0 */
    uint32_t (*canImport)(void *, uint32_t player, int32_t trader, int32_t resource); /* 0x004435F0 */
    uint32_t (*yardCanImport)(void *, int32_t walker, uint32_t owner, int32_t yard, uint32_t route); /* 0x0045D180 */
    uint32_t (*yardCanExport)(void *, int32_t walker, uint32_t owner, int32_t yard, uint32_t route); /* 0x0045CF50 */
    int32_t (*distance)(void *, int32_t x1, int32_t y1, int32_t x2, int32_t y2,
        int32_t region1, int32_t region2);                                            /* 0x0045DC50 */
    int32_t (*roadAccess)(void *, int32_t x, int32_t y, int32_t size);               /* 0x00480180 */
} TraderYardOperations;

typedef struct TraderYardContext {
    const BuildingRecord *buildings;            /* 0x007999D8, stride 0x108, ids 1..3999 */
    const WalkerRecord *walkers;              /* 0x00BCD5F8, stride 0x184 */
    CityRecord *players;                    /* 0x00EA1870 */
    const uint32_t *currentPlayer;      /* 0x00EAAC28 */
    const uint8_t *storagePolicies;     /* 0x007900C2, 0xC4 per slot */
    const uint8_t *storageSlotFlags;   /* 0x007900C1, same stride */
    int32_t *exportable;                 /* 0x00775780, [1..35] */
    int32_t *importable;                 /* 0x007756F0, [1..35] */
    int32_t *roadX, *roadY;            /* 0x00D3B4E4/0x00D3B4E0 */
} TraderYardContext;

/* Complete typed C translation of Pharaoh.exe 0x004450C0: the storage yard
   a land trader `walker` should visit: staffed yards it can buy from or sell
   to, scored 32 minus 4 per part holding a resource it buys and, for yards
   wanting its goods, 16 per empty part and 8 per part holding the rotated
   wanted resource (+0x42C4) below 400, plus distance. EAX yard or 0. */
int32_t TraderYardSearch(const TraderYardContext *c,
    const TraderYardOperations *o, int32_t walker, int32_t x, int32_t y, int32_t trader,
    int32_t region);
