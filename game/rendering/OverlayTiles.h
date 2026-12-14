#pragma once

#include <stdint.h>

#include "rendering/CityGround.h"
#include "rendering/OverlayColumns.h"
#include "building/BuildingRecord.h"
#include "walker/WalkerRecord.h"

/* Host-bound operations. Building predicates return the native logical value
   (AL or EAX as noted); the draw callbacks are 0x0053E590 and 0x0053F250 on
   receiver 0x00F55BB0. */
typedef struct OverlayTileOperations {
    void *userData;
    void (*drawImage)(void *userData, int32_t image, int32_t x, int32_t y); /* 0x0053E590, receiver 0x00F55BB0 */
    void (*drawTop)(void *userData, int32_t image, int32_t x, int32_t y);   /* 0x0053F250, receiver 0x00F55BB0 */
    uint8_t (*showsBuilding)(void *userData, int32_t building);          /* 0x00431690 AL */
    void (*tileToPixel)(void *userData, int32_t x, int32_t y,
        int32_t *pixelX, int32_t *pixelY);                                 /* 0x004F0BA0 */
    uint8_t (*isFarm)(void *userData, int32_t building);                 /* 0x00488030 AL */
    int32_t (*hasSpecialService)(void *userData, int32_t building);     /* 0x00459FF0 */
    uint32_t (*resourceIsPermitted)(void *userData, int32_t building);  /* 0x00459240 */
    uint8_t (*isFloodplainFarm)(void *userData, int32_t building);      /* 0x00488050 AL */
    void (*updateEvolveText)(void *userData, int32_t building);         /* 0x00454190 */
    /* 0x00460FB0 receives the address of the caller's building argument. */
    uint8_t (*wharfNeedsBoat)(void *userData, int32_t *building);       /* AL */
    int32_t (*storageAmount)(void *userData, int32_t building, int32_t resource); /* 0x0045D510 */
    void (*drawStorageGoods)(void *userData, int32_t building, int32_t tile,
        int32_t x, int32_t y);                                               /* 0x00442280 */
    void (*drawFarmCrops)(void *userData, int32_t building, int32_t x, int32_t y,
        int32_t top);                                                        /* 0x00488C20 on 0x00BCA350 */
} OverlayTileOperations;

typedef struct OverlayTileContext {
    const CityGroundScan *scan;   /* 0x0070E440 metrics, tile 0x0070E488 */
    const uint32_t *terrain;             /* 0x00AF598C */
    const uint32_t *images;              /* 0x00B7482C */
    const uint8_t *footprints;           /* 0x00B285CC */
    const int16_t *buildingIds;         /* 0x00B4E6FC */
    const uint8_t *edges;                /* 0x00B67D1C */
    const uint8_t *random;               /* 0x00ACF85C */
    const int8_t *desirability;          /* 0x00AC2D4C */
    BuildingRecord *buildings;                  /* 0x007999D8, stride 0x108 */
    const WalkerRecord *walkers;              /* 0x00BCD5F8 */
    const uint8_t *modelWorkers;        /* 0x00705EB8 DWORD, stride 0x28 by type */
    const int32_t (*imageGroups)[2];    /* 0x00F55BB0, base at [group][1] */
    const TileOffset *sizeOffsets[5]; /* 0x005D0050/70/B8/138/200, sizes 2..6 */
    const int32_t *edgeKinds;           /* 0x005D267C, 4+9+16+25+36 entries */
    const int32_t (*partOffsets)[2];    /* 0x005D1FF8 */
    const int32_t *viewOrientation;     /* 0x00BCA2E0 */
    const uint32_t *overlay;             /* 0x00E94E0C */
    uint32_t *activeImage;              /* 0x00D3B5C0 */
    const uint8_t *fertility;            /* 0x00A5D4CC */
    const OverlayTileOperations *ops;
} OverlayTileContext;

extern const TileOffset overlayTileOffsets[90]; /* 0x005D0050 */
extern const int32_t overlayEdgeKinds[90]; /* 0x005D267C */
extern const int32_t overlayPartOffsets[4][2]; /* 0x005D1FF8 */
extern const int32_t *const overlayBuildingTypes[52]; /* 0x005D25AC */

void OverlayDrawWaterGround(OverlayTileContext *c, int32_t x, int32_t y); /* 0x00431CE0 */
void OverlayDrawWaterBuilding(OverlayTileContext *c, int32_t x, int32_t y,
    uint32_t waterBits, uint8_t top);                                            /* 0x004321A0 */
void OverlayDrawWaterTop(OverlayTileContext *c, int32_t x, int32_t y);    /* 0x00432320 */
void OverlayDrawIrrigationGround(OverlayTileContext *c, int32_t x, int32_t y); /* 0x00432620 */
void OverlayUpdateBuildingProblems(OverlayTileContext *c, int32_t building); /* 0x00432920 */
void OverlayDrawBuildingProblems(OverlayTileContext *c, int32_t building,
    int32_t x, int32_t y, int32_t variant);                                       /* 0x00432D30 */
void OverlayDrawDesirability(OverlayTileContext *c, int32_t x, int32_t y,
    uint8_t top);                                                                 /* 0x00433760 */
void OverlayDrawImageForward(OverlayTileContext *c, int32_t image,
    int32_t x, int32_t y);                                                        /* 0x00433980 */
void OverlayDrawTopForward(OverlayTileContext *c, int32_t image,
    int32_t x, int32_t y);                                                        /* 0x004339A0 */
void OverlayDrawDesirabilityTop(OverlayTileContext *c, int32_t x, int32_t y); /* 0x004339C0 */
/* Goods overlay: storage buildings and houses shade by the amount of `resource`
   (`houseResource` selects the house/0x46 stock word). */
void OverlayDrawGoodsGround(OverlayTileContext *c, int32_t x, int32_t y,
    int32_t resource, int32_t houseResource);                                     /* 0x00434AA0 */
void OverlayDrawFertilityGround(OverlayTileContext *c, int32_t x, int32_t y); /* 0x00434E10 */
void OverlayDrawFertilityTop(OverlayTileContext *c, int32_t x, int32_t y);    /* 0x00435050 */
/* Building top with the service status icons of DWORD +0x100 (bits 0..13). */
void OverlayDrawBuildingStatusTop(OverlayTileContext *c, int32_t building,
    int32_t x, int32_t y);                                                         /* 0x00435E70 */
