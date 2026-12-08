#ifndef PHARAOH_MONUMENTS_TILE_REMOVAL_H
#define PHARAOH_MONUMENTS_TILE_REMOVAL_H

#include "pharaoh/monuments/stages.h"

#include <stdint.h>

typedef void (*PharaohRemoveBuildingTileFunction)(
    void *user_data, int32_t building_id, int32_t x, int32_t y);
typedef void (*PharaohSetTerrainFunction)(
    void *user_data, int32_t x, int32_t y, uint32_t terrain);

/* The native monument tile owners read the building record and the map
   grids directly (228-tile rows from the grid start 0x00BCA2D8). The royal
   tomb part tables live at object +0x1E5C (small), +0x1CBC (medium),
   +0x4EE0 (large) and +0x5C88 (grand), the last (shaft) part at object +0x50: small 0x006F9320, medium 0x006F5648, large 0x006DE9E0,
   grand 0x006E9188. */
typedef struct PharaohMonumentTileContext {
    const PharaohMonumentStageBuilding *buildings; /* 0x007999D8 */
    const int32_t *map_grid_start; /* 0x00BCA2D8 */
    int32_t *tile_rows; /* 0x00BC9738 */
    int32_t *tile_columns; /* 0x00BC973C */
    int16_t *building_ids; /* 0x00B4E6FC */
    uint32_t *terrain; /* 0x00AF598C */
    uint8_t *bitfields; /* 0x00B285CC */
    uint8_t *canals; /* 0x00AE8E7C */
    uint8_t *building_damage; /* 0x00ADC36C */
    uint8_t *edge; /* 0x00B67D1C */
    int16_t *sprite; /* 0x00A9CC1C */
    const PharaohRoyalTombPartDesc *small_tomb_descs; /* 0x006FB17C */
    const PharaohRoyalTombPartDesc *medium_tomb_descs; /* 0x006F7304 */
    const PharaohRoyalTombPartDesc *large_tomb_descs; /* 0x006E38C0 */
    const PharaohRoyalTombPartDesc *grand_tomb_descs; /* 0x006EEE10 */
    int32_t small_last_part; /* 0x006F9370 */
    int32_t medium_last_part; /* 0x006F5698 */
    int32_t large_last_part; /* 0x006DEA30 */
    int32_t grand_last_part; /* 0x006E91D8 */
    PharaohRemoveBuildingTileFunction remove_tile; /* 0x0047C480 */
    PharaohSetTerrainFunction set_terrain; /* 0x00477A40 */
    void *user_data;
} PharaohMonumentTileContext;

void pharaoh_pyramid_stamp_footprint(
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t building_id, int32_t map_width, int32_t map_height,
    int32_t grid_start, const int32_t *farm_display_tile_offsets,
    uint32_t *terrain, int16_t *building_ids,
    int32_t *map_ring_search_tile);

void pharaoh_abu_simbel_remove_tiles(PharaohMonumentTileContext *context,
    const PharaohMonumentPartDesc *parts, int32_t building_id);
void pharaoh_library_remove_tiles(PharaohMonumentTileContext *context,
    const PharaohMonumentPartDesc *parts, int32_t building_id);
void pharaoh_caesareum_remove_tiles(PharaohMonumentTileContext *context,
    const PharaohMonumentPartDesc *parts, int32_t building_id);
void pharaoh_lighthouse_remove_tiles(PharaohMonumentTileContext *context,
    const PharaohMonumentPartDesc *parts, int32_t building_id);
void pharaoh_royal_tomb_clear_tiles(PharaohMonumentTileContext *context,
    int32_t building_id, const PharaohRoyalTombPartDesc *descs,
    int32_t last_part);
void pharaoh_small_royal_tomb_clear_tiles(
    PharaohMonumentTileContext *context, int32_t building_id);
void pharaoh_medium_royal_tomb_clear_tiles(
    PharaohMonumentTileContext *context, int32_t building_id);
void pharaoh_large_royal_tomb_clear_tiles(
    PharaohMonumentTileContext *context, int32_t building_id);
void pharaoh_grand_royal_tomb_clear_tiles(
    PharaohMonumentTileContext *context, int32_t building_id);

#endif
