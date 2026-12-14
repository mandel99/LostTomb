#pragma once

#include <stdint.h>

#include "building/ConstructionSiteChecks.h"
#include "building/TempleImages.h"
#include "rendering/CityBuildingGhost.h"
#include "rendering/UpperSpriteDraw.h"
#include "religion/BuildingTypes.h"
#include "map/SurfaceTiles.h"
#include "rendering/ImageDraw.h"
#include "runtime/CityView.h"


typedef struct GhostPartsContext {
    const CityViewContext *view;     /* read by projection 004F0BA0 */
    ImageDrawContext *images;        /* masked draw 0053F4F0, receiver F55BB0 */
    const int32_t *ghostImage;             /* 0x00F56BE4 */
    MapSurfaceContext *surface;      /* read by 0047C880 */
    const GatehouseImagePart *squares; /* 0x005DF810, 4 rows */
    /* sun temple preview */
    const MonumentPlacementContext *placement; /* read by 00541AE0 */
    const MonumentImagePart *sunParts;        /* 0x00601DD8, 100 rows */
    const uint32_t *cursorCell;            /* 0x00BCA300 */
    const int32_t *cursorX, *cursorY;     /* 0x00BCA304/0x00BCA308 */
    const int32_t *viewOrientation;        /* 0x00BCA2E0 */
    const int32_t *tileWidth, *tileHeight; /* 0x0070E45C/0x0070E44C */
    const int32_t *offsetCounts;           /* 0x005CFCD4, by footprint size */
    const int32_t (*tileOffsets)[2];       /* 0x005CFCF0 */
    /* gatehouse preview */
    const int16_t *godStatuses;            /* 004C53D0 input */
    const int32_t *terrainImageGroups;    /* 0x005DF778, by god status result */
    const int32_t *partImageGroups;       /* 0x005DF768, 4 rows (0x1AE = terrain) */
    const int32_t (*partOrders)[4];        /* 0x005DF78C, by rotation 0..7 */
    const GhostImageGroup *imageGroups; /* 0x00F55BB4 */
    int32_t *cursorOrientation;            /* 0x00BC9714 */
    int32_t *placementBlocked;             /* 0x00605994 */
    uint16_t *tint;                         /* 0x0070E120 */
    const UpperSpriteDrawContext *upper; /* read by 0053F250 */
    int16_t (*asyncKeyState)(int32_t key);  /* GetAsyncKeyState, IAT 0x0056F1E4 */
} GhostPartsContext;

/* Complete typed C translations of Pharaoh.exe entries. */
void GhostDrawSquares(const GhostPartsContext *c, int32_t x, int32_t y,
    int32_t orientation);                                               /* 0x004C0040 */
void GhostDrawSunTemple(const GhostPartsContext *c);  /* 0x00541C00 */
void GhostDrawGatehouse(const GhostPartsContext *c);   /* 0x004BFCD0 */
