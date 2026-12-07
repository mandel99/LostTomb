#ifndef PHARAOH_MAP_CONSTRUCTION_ROUTES_H
#define PHARAOH_MAP_CONSTRUCTION_ROUTES_H
#include "pharaoh/map/terrain_queries.h"
#include "pharaoh/simulation/flood_simulation.h"

typedef struct PharaohConstructionRouteQueries {
    const uint32_t *terrain; /* 0x00AF598C */
    const int32_t *image_ids; /* 0x00B7482C */
    const int32_t *orientation; /* 0x00BCA2E0 */
    const int16_t *building_ids; /* 0x00B4E6FC */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohFloodTile *const *flood_tiles; /* 0x00D05720 */
    const int8_t *height_values; /* 0x00AC2D4C */
    const uint8_t *property_flags; /* 0x00B285CC */
    const uint32_t *distances; /* 0x00EED760, the distance builder's storage */
    uint32_t *road_flags; /* 0x00BC97C0, eight DWORDs; only cardinal slots change */
    const int32_t *group_f56b84; /* 0x00F56B84 */
    const int32_t *group_f56c34; /* 0x00F56C34 */
    const int32_t *group_f56cd4; /* 0x00F56CD4 */
    const int32_t *group_f5695c; /* 0x00F5695C */
    const int32_t *group_f56c44; /* 0x00F56C44 */
    const int32_t *group_f56c94; /* 0x00F56C94 */
} PharaohConstructionRouteQueries;

typedef struct PharaohConstructionRouteContext {
    const PharaohConstructionRouteQueries *queries;
    const int32_t *map_origin; /* 0x00BCA2D8 */
    const uint8_t *routing; /* 0x00EE0C50, current native routing-cost grid */
    uint32_t *distances; /* 0x00EED760, 51984 cells */
    uint32_t *queue; /* 0x00F203A0, 51984 cells */
    uint8_t *marks; /* 0x00EAE010, 51984 bytes */
    uint32_t *start; /* 0x00EAE004 */
    uint32_t *head; /* 0x00EAE00C */
    uint32_t *tail; /* 0x00EAE008 */
    uint32_t *calls; /* 0x00EADFD4 */
} PharaohConstructionRouteContext;

/* Complete0047E0D0/0047E090/0051C510/0051C630 and0051B680/0051C790.
   Real shared bordered maps, pointer objects, lookup groups, scratch and queue
   required. No invented border/ID/cycle limits. Crossing exposes logical AL. */
uint32_t pharaoh_map_adjacent_road_count(const PharaohConstructionRouteQueries *,uint32_t);
uint8_t pharaoh_map_road_has_crossing(const uint32_t *terrain,int32_t tile);
uint32_t pharaoh_map_can_place_road_on_canal_object(
    const PharaohConstructionRouteQueries *,uint32_t);
uint32_t pharaoh_map_can_place_canal_on_road(
    const PharaohConstructionRouteQueries *,uint32_t);
uint32_t pharaoh_map_construction_distances(
    const PharaohConstructionRouteContext *,int32_t x,int32_t y,int32_t mode);
uint32_t pharaoh_map_construction_wall_distances(
    const PharaohConstructionRouteContext *,int32_t x,int32_t y);

struct PharaohFerryMapContext;
/* Bind the same native EED760/F203A0/EAE004/008/00C and BC97C0 owners
   already used by ferries. Other world fields/marks/counter remain caller
   inputs; no replacement buffers are allocated or zero defaults installed. */
void pharaoh_construction_routes_bind_shared(PharaohConstructionRouteContext *,
    PharaohConstructionRouteQueries *,const struct PharaohFerryMapContext *);
/* First-image view of the actual loaded native eight-byte sprite groups. */
void pharaoh_construction_routes_bind_groups(PharaohConstructionRouteQueries *,
    const int32_t *image_group_first);
#endif
