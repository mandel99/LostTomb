#ifndef PHARAOH_TERRAIN_UPDATES_LIVE_H
#define PHARAOH_TERRAIN_UPDATES_LIVE_H
#include "pharaoh/building/type_queries.h"
typedef struct PharaohWallServiceLive {
    const int32_t *width,*height,*origin; /* BCA2D0/D4/D8 */
    const uint32_t *terrain; /* AF598C */
    const int16_t *building_ids; /* B4E6FC */
    int16_t *wall_values; /* A9CC1C */
    PharaohBuildingTypeRecord *buildings; /* 7999D8 */
    const PharaohBuildingModelRecord *models;
    int32_t *maximum,*tile,*x,*y; /* 9AB9E0, BC9768, D3B4E4, D3B4E0 */
} PharaohWallServiceLive;
int32_t pharaoh_map_reduce_wall_and_building_values(PharaohWallServiceLive *c,int32_t x,int32_t y); /*00482C10*/
typedef struct PharaohUndoTickLive {
    int32_t *active,*enabled,*ticks; /* BC9694/8C/88 */
    const int32_t *kind,*count; /* BC9690,BC95F0 */
    const uint8_t *earthquake; /* 78A624 */
    uint8_t *redraw; /* E38DCA */
    PharaohBuildingTypeRecord *snapshot; /* BA7888 */
    int16_t *ids; /* BA746C */
    const PharaohBuildingTypeRecord *buildings;
} PharaohUndoTickLive;
void pharaoh_map_update_undo_timer(PharaohUndoTickLive *c); /*00485DC0*/
typedef struct PharaohBridgeSpanLive {
    const int32_t *origin; /* BCA2D8 */
    const uint32_t *terrain; /* AF598C */
    const uint8_t *marks; /* EE0C50 */
    const int32_t *neighbor_offsets; /* 005F80FC, eight entries */
    int32_t *direction,*length,*end,*step,*start; /* BC96F4/F8/FC/9700/9704 */
} PharaohBridgeSpanLive;
void pharaoh_map_find_short_water_span(PharaohBridgeSpanLive *c,int32_t x,int32_t y); /*0047F200*/
#endif
