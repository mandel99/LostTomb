#pragma once

#include <stdint.h>
#include "scenario/PlayerRecord.h"
#include "building/BuildingRecord.h"

/* Native state of the tile collapse/robbery handler 0x00469140 and its
   neighbours 0x004690F0 and 0x00469F80. */
typedef struct CellCollapseContext {
    BuildingRecord *buildings;             /* 0x007999D8, stride 0x108 */
    const int32_t *highestBuilding;/* 0x0078D790 */
    const int16_t *buildingIds;    /* 0x00B4E6FC */
    const uint32_t *terrain;        /* 0x00AF598C */
    CityRecord *players;               /* 0x00EA1870 */
    const uint32_t *currentPlayer; /* 0x00EAAC28 */
    const uint32_t *difficulty;     /* 0x00E39080, index 0..4 */
    int32_t *undoVenueFlag;       /* 0x0077567C */
    int32_t *moneyPopup;           /* 0x00E950DC */
    int16_t *heat;                  /* 0x00A9CC1C */
    const int32_t *gridStart;      /* 0x00BCA2D8 */
    int32_t *routingDirty;         /* 0x00BC9694 */
    void *user;
    void (*killSentriesAt)(void *user, int32_t x, int32_t y);                  /* 0x004B7510 */
    void (*clearBuildingRect)(void *user, int32_t id, int32_t x, int32_t y, int32_t w,
        int32_t h);                                                              /* 0x0047C2B0 */
    void (*complexClearParts)(void *user, int32_t id);                         /* 0x004C03D0 */
    void (*undoVenueRemove)(void *user, int32_t id, int32_t kind);             /* 0x0043FD00 */
    void (*refreshMoneyValues)(void *user);                                    /* 0x004684E0 */
    void (*postWarning)(void *user, int32_t id, int32_t a, int32_t b);          /* 0x004E2970 */
    void (*spawnDust)(void *user, int32_t x, int32_t y, int32_t size, uint8_t collapse); /* 0x0048C0E0 */
    void (*destroyLinkedParts)(void *user, int32_t id, int32_t flag);          /* 0x004695D0 */
    void (*repairSentries)(void *user);                                         /* 0x00497B90 */
    void (*refreshWallRegion)(void *user, int32_t x, int32_t y, int32_t size); /* 0x0047AFD0 */
    void (*refreshChannelRegion)(void *user, int32_t x0, int32_t y0, int32_t x1, int32_t y1,
        int32_t flag);                                                           /* 0x0047BAE0 */
    void (*routingInitCitizen)(void *user);                                    /* 0x00517370 */
    void (*routingInitNoncitizen)(void *user);                                 /* 0x00517660 */
    void (*routingInitWalls)(void *user);                                      /* 0x005178E0 */
    void (*playSound)(void *user, int32_t id);                                  /* 0x0053B090 */
    void (*routingUpdateCitizenRect)(void *user, int32_t x0, int32_t y0, int32_t x1,
        int32_t y1, int32_t flag);                                               /* 0x00516F90 */
    void (*routingUpdateNoncitizenRect)(void *user, int32_t x0, int32_t y0, int32_t x1,
        int32_t y1);                                                             /* 0x005173A0 */
} CellCollapseContext;

/* 0x004690F0: raise the WORD heat of grid cell; collapse it above threshold. */
void CityCellAddHeat(CellCollapseContext *c, int32_t cell, int32_t threshold);
/* 0x00469140: collapse the building or terrain at cell (x, y); houses, mansions
   and treasury holders lose money by the difficulty rate {0,15,30,60,100}. */
void CityCellCollapse(CellCollapseContext *c, int32_t x, int32_t y, int32_t cell);
/* 0x00469F80: destroy the first active building of type; returns its grid
   offset DWORD (+0x0C), or 0. */
int32_t CityDestroyFirstOfType(CellCollapseContext *c, int32_t type);
