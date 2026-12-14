#pragma once
#include "scenario/SceneRouting.h"
#include "map/SurfaceTiles.h"
#include "building/OccupancyQuery.h"
#include "map/FarmTiles.h"
#include "walker/TileChain.h"

typedef struct FloodTilePlayer {
    uint8_t reserved[0x4998];
    int32_t floodFarmPolicy; /* 0x4998 */
    uint8_t tail[0x49d8 - 0x499c];
} FloodTilePlayer;
typedef struct FloodTileLiveContext {
    uint32_t *terrain; /* 0x00AF598C */
    uint8_t *fertility; /* 0x00A5D4CC */
    uint8_t *footprint; /* 0x00B285CC */
    uint8_t *nativeTileByte; /* 0x00ADC36C */
    const int16_t *buildingIds; /* 0x00B4E6FC */
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    WalkerTileChainContext *chain; /* walkers 0x00BCD5F8, heads 0x00B350DC */
    FloodTilePlayer *players; /* 0x00EA1870 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const int32_t *mapOrigin; /* 0x00BCA2D8 */
    uint32_t *adjacentTile; /* 0x00BC9768 */
    uint32_t *adjacentFlags; /* 0x00BC97C0, eight DWORDs */
    SceneRouting *routing;
    MapSurfaceContext *surface;
    OccupancyState *occupancy;
    const FarmTileDrawContext *farmDraw;
    void *numericUser;
    /* Execute FILD(depth), FMUL(first), FMUL(second), then native __ftol.
       Return the low byte of EAX. Adapter owns x87 precision/status. */
    uint8_t (*fertilityX87)(void *user, int32_t depth, double first, double second);
} FloodTileLiveContext;
void FloodTileUpdateLive(FloodTileLiveContext *c,
    const FloodTile *tile, uint8_t flooded); /* 0x004BD950 */
