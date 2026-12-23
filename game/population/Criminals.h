#pragma once

#include <stdint.h>
#include "building/ModelTypes.h"
#include "scenario/PlayerRecord.h"
#include "building/BuildingRecord.h"
#include "walker/WalkerRecord.h"

/* Native state for house criminal spawning (0x00469B90..0x00469E40). */
typedef struct CriminalContext {
    BuildingRecord *buildings;              /* 0x007999D8, stride 0x108 */
    WalkerRecord *walkers;                /* 0x00BCD5F8, stride 0x184 */
    const int32_t *highestBuilding; /* 0x0078D790 */
    const HouseModel *houseModels;  /* 0x0070CDCC */
    const CityRecord *players;          /* 0x00EA1870 */
    const uint32_t *currentPlayer;  /* 0x00EAAC28 */
    int32_t *tick;                   /* 0x00978D80 */
    const uint8_t *const *currentText; /* 0x00E20768, the selected text */
    const int8_t *robberWarning;    /* 0x00E38EA8, the mission id */
    const int32_t *resources;        /* 0x00784E7C, 35 DWORD amounts */
    const int32_t *roadX;           /* 0x00D3B4E4 */
    const int32_t *roadY;           /* 0x00D3B4E0 */
    void *user;
    void (*selectText)(void *user, int32_t group, int32_t entry);             /* 0x004CC110 */
    int32_t (*roadWithin)(void *user, int32_t x, int32_t y, int32_t size, int32_t distance); /* 0x0047FE60 */
    int32_t (*createWalker)(void *user, uint8_t owner, int32_t type, int32_t x, int32_t y,
        int8_t direction);                                                      /* 0x004B4800 */
} CriminalContext;

/* 0x00469B90: every tenth call, spawn up to 2% of the city population (player
   DWORD +0x24) as criminals from houses whose crime counter reached 1000. */
void CriminalsUpdate(CriminalContext *c);
/* 0x00469C60: count times, spawn from the house with the largest crime counter.
   The crime counter reset keeps the native index after the scan (highest + 1). */
void CriminalsSpawnWorst(CriminalContext *c, int32_t count);
/* 0x00469D50: whether tomb robbers have a target: an unrobbed tomb building in
   missions whose text 307 line has 'A'/'V' at index 4, or a stocked valuable resource. Only AL is defined. */
uint8_t CriminalsRobbersHaveTarget(CriminalContext *c);
/* 0x00469E40: spawn walker 0x17 (thief) or 0x18 (tomb robber) for a house. */
void CriminalsSpawn(CriminalContext *c, int32_t buildingId, uint8_t robber);
