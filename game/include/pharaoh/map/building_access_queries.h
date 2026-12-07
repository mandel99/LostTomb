#ifndef PHARAOH_MAP_BUILDING_ACCESS_QUERIES_H
#define PHARAOH_MAP_BUILDING_ACCESS_QUERIES_H
#include "pharaoh/building/type_queries.h"
#include "pharaoh/map/road_network_types.h"
#include "pharaoh/map/grid_geometry.h"

typedef struct PharaohRoadAccessMap {
    const uint32_t *terrain;                    /* 0x00AF598C */
    const int32_t *routing_distance;            /* 0x00EED760 */
    const uint8_t *region_color;                /* 0x00A76AEC */
    const PharaohRoadNetworkRank *preferred_regions; /* player record +0x46AC */
    const int32_t (*perimeter_offsets)[24];     /* 0x005CC9E0 */
    const int32_t (*coordinate_offsets)[24][2]; /* 0x005CCE98 */
    int32_t origin;                             /* 0x00BCA2D8 */
    int32_t *result_x;                          /* 0x00D3B4E4 */
    int32_t *result_y;                          /* 0x00D3B4E0 */
    int32_t width;                              /* 0x00BCA2D0 */
    int32_t height;                             /* 0x00BCA2D4 */
    int32_t *last_tile;                         /* 0x00BC9768 */
} PharaohRoadAccessMap;

typedef struct PharaohMastabaEntranceRow {
    int32_t entry;
    uint8_t reserved_04[124];
} PharaohMastabaEntranceRow;
typedef struct PharaohPyramidEntranceRow {
    int32_t entry;
    uint8_t reserved_04[956];
} PharaohPyramidEntranceRow;
typedef struct PharaohPyramidEntranceDirection {
    int32_t direction;
    int32_t native_04;
} PharaohPyramidEntranceDirection;
typedef struct PharaohSpecialEntryMap {
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const PharaohMastabaEntranceRow *mastaba_entries; /* 0x005F5498 */
    const PharaohPyramidEntranceRow *pyramid_entries; /* 0x005F3878 */
    const PharaohPyramidEntranceDirection *layout_directions; /* 0x005E4EF8 */
    const int32_t *pyramid_style; /* 0x005E4EF4 */
    const int32_t *origin; /* 0x00BCA2D8 */
} PharaohSpecialEntryMap;

uint32_t pharaoh_building_find_access(const PharaohRoadAccessMap *map,
    int32_t x,int32_t y,uint32_t size);
uint32_t pharaoh_building_find_wide_access(const PharaohRoadAccessMap *map,
    int32_t x,int32_t y,uint32_t size);
uint32_t pharaoh_building_has_access_neighbor(const PharaohRoadAccessMap *map,
    int32_t x,int32_t y,uint32_t size);
uint32_t pharaoh_map_closest_road_within_radius(const PharaohRoadAccessMap *map,
    int32_t x,int32_t y,uint32_t size,int32_t radius,uint32_t skip);
uint32_t pharaoh_map_road_exists_within_distance(const PharaohRoadAccessMap *map,
    int32_t x,int32_t y,uint32_t size,int32_t distance);
uint8_t pharaoh_building_special_entry(const PharaohSpecialEntryMap *map,
    int32_t building_id,uint32_t *tile,int32_t *x,int32_t *y);
int32_t pharaoh_map_sphinx_access_tile(int32_t map_grid_start,
    int32_t x,int32_t y,int32_t *result_x,int32_t *result_y);
#endif
