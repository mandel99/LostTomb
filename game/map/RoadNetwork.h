#pragma once

#include "scenario/SavedGameInitialize.h"
#include "map/RoadNetworkTypes.h"

enum { RoadGridTiles = 51984, RoadQueueSize = 1000 };
typedef struct RoadNetworkContext {
    /* Width, height, start and border. */
    const SavedGameGeometry *geometry; /* 0x00BCA2D0 */
    CityRecord *players; /* 0x00EA1870 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const uint32_t *terrain; /* 0x00AF598C */
    const int8_t *citizenRouting; /* 0x00EE0C50 */
    uint8_t *regions; /* 0x00A76AEC */
    uint8_t *shades; /* 0x00A69FDC */
    uint32_t regionSize; /* 0x0078C400 */
    uint32_t shadeSteps; /* 0x0078C404 */
    uint32_t shade; /* 0x0078C408 */
    uint32_t queueHead; /* 0x0078C410 */
    uint32_t queueTail; /* 0x0078C40C */
    uint32_t *scanTile; /* 0x00BC9768, the scene's one scan cell */
    /* RoadQueueSize tiles. */
    uint32_t *queue; /* 0x0078C414 */
} RoadNetworkContext;

void MapColorRoadRegion(RoadNetworkContext *c,
    uint32_t tile, uint8_t region);
void CityRebuildRoadNetworks(RoadNetworkContext *c);
