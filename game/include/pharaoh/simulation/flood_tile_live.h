#ifndef PHARAOH_FLOOD_TILE_LIVE_H
#define PHARAOH_FLOOD_TILE_LIVE_H
#include "pharaoh/scenario/scene_routing.h"
#include "pharaoh/map/surface_tiles.h"
#include "pharaoh/building/occupancy_query.h"
#include "pharaoh/map/farm_tiles.h"
#include "pharaoh/walker/tile_chain.h"

typedef struct PharaohFloodTilePlayer {
    uint8_t reserved[0x4998];
    int32_t flood_farm_policy; /* 0x4998 */
    uint8_t tail[0x49d8 - 0x499c];
} PharaohFloodTilePlayer;
typedef struct PharaohFloodTileLiveContext {
    uint32_t *terrain; /* 0x00AF598C */
    uint8_t *fertility; /* 0x00A5D4CC */
    uint8_t *footprint; /* 0x00B285CC */
    uint8_t *native_tile_byte; /* 0x00ADC36C */
    const int16_t *building_ids; /* 0x00B4E6FC */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerTileChainContext *chain; /* walkers 0x00BCD5F8, heads 0x00B350DC */
    PharaohFloodTilePlayer *players; /* 0x00EA1870 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const int32_t *map_origin; /* 0x00BCA2D8 */
    uint32_t *adjacent_tile; /* 0x00BC9768 */
    uint32_t *adjacent_flags; /* 0x00BC97C0, eight DWORDs */
    PharaohSceneRouting *routing;
    PharaohMapSurfaceContext *surface;
    PharaohOccupancyState *occupancy;
    const PharaohFarmTileDrawContext *farm_draw;
    void *numeric_user;
    /* Execute FILD(depth), FMUL(first), FMUL(second), then native __ftol.
       Return the low byte of EAX. Adapter owns x87 precision/status. */
    uint8_t (*fertility_x87)(void *user, int32_t depth, double first, double second);
} PharaohFloodTileLiveContext;
void pharaoh_flood_tile_update_live(PharaohFloodTileLiveContext *c,
    const PharaohFloodTile *tile, uint8_t flooded); /* 0x004BD950 */
#endif
