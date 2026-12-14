#pragma once

#include <stdint.h>
#include "building/TypeQueries.h"

typedef struct MapTerrainView {
    uint32_t *terrain; /* 0x00AF598C */
    int32_t origin; /* 0x00BCA2D8 */
    int32_t width; /* 0x00BCA2D0 */
    int32_t height; /* 0x00BCA2D4 */
} MapTerrainView;

uint8_t MapTerrainCountNeighboursWith(
    const uint32_t *terrain, uint32_t mask, int32_t offset);
int32_t MapTerrainCountNeighboursMatching(
    const uint32_t *terrain, uint32_t requiredMask,
    uint32_t forbiddenMask, int32_t offset);
uint8_t MapTerrainMaskHasOpenCorner(
    const uint32_t *terrain, int32_t tile, uint32_t mask,
    uint8_t checkOppositeDiagonals);

typedef struct MapTileAreaOffset {
    uint32_t gridOffset, reserved;
} MapTileAreaOffset;

typedef struct MapTileArea {
    const MapTerrainView *map;
    const uint32_t *imageIds; /* 0x00B7482C */
    const MapTileAreaOffset (*offsets)[6]; /* 0x005CC8C0 */
    uint32_t *currentTile; /* 0x00BC9768 */
} MapTileArea;

void MapAdjacentTerrainAny(uint32_t out[8],
    const uint32_t *terrain, int32_t tile, uint32_t mask);
void MapAdjacentTerrainAll(uint32_t out[8],
    const uint32_t *terrain, int32_t tile, uint32_t mask);
void MapAdjacentTerrainIncludeExclude(uint32_t out[8],
    const uint32_t *terrain, int32_t tile, uint32_t include, uint32_t exclude);
void MapAdjacentTerrainAddBits(uint32_t out[8],
    const uint32_t *terrain, int32_t tile, uint32_t mask, uint32_t shift);
void MapAdjacentRoadFlags(uint32_t out[8],
    const uint32_t *terrain, const uint8_t *propertyFlags, int32_t tile);
uint32_t MapAdjacentFloodplainCardinals(uint32_t out[8],
    const uint32_t *terrain, int32_t tile);
void MapAdjacentAddCanalFlags(uint32_t out[8],
    const uint32_t *terrain, int32_t tile);
int32_t MapTerrainRectangleFits(const MapTileArea *c,
    int32_t x, int32_t y, int32_t width, int32_t height,
    uint32_t flags, uint32_t imagePlusOne);
int32_t MapTerrainLeastConnectedNeighbor(
    const uint32_t *terrain, int32_t tile, uint32_t mask);

typedef struct MapRockVariantContext {
    uint32_t *adjacent; /* 0x00BC97C0: 16 DWORDs; native clears the eight following slots too */
    uint32_t *currentTile; /* 0x00BC9768 */
    const uint32_t *terrain; /* 0x00AF598C */
    const int16_t *buildingIds; /* 0x00B4E6FC */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    const uint8_t *random; /* 0x00ACF85C */
    int32_t orientation; /* 0x00BCA2E0 */
} MapRockVariantContext;

extern const int32_t royalTombRockOffsets[14][4];

int32_t MapRoyalTombRockVariant(MapRockVariantContext *c,
    uint32_t tile);

void MapAdjacentFlagsInvert(uint32_t flags[8]);
void MapAdjacentFlagsNormalize(uint32_t flags[8]);
int32_t MapAdjacentFlagsCount(const uint32_t flags[8]);
