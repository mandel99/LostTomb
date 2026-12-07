#ifndef PHARAOH_MAP_LOAD_RESET_LIVE_H
#define PHARAOH_MAP_LOAD_RESET_LIVE_H
#include "pharaoh/map/scene_grid.h"
#include "pharaoh/map/moisture.h"
#include "pharaoh/simulation/flood_settings.h"
#include "pharaoh/simulation/flood_build.h"
#include "pharaoh/events/event_queries.h"
#include "pharaoh/scenario/scene_assets.h"
#include "pharaoh/commerce/empire_images.h"
#include "pharaoh/ui/empire_hit_testing.h"
#include "pharaoh/runtime/city_view.h"
#include "pharaoh/building/type_queries.h"
typedef struct PharaohRouteResetRecord {uint8_t bytes[106];} PharaohRouteResetRecord;
typedef struct PharaohMapLoadResetContext {
    uint32_t *images,*terrain,*scratch; /* B7482C, terrain owner, A43EAC */
    const int32_t *row_count,*row_x_start,*row_x_end,*row_start_offset;
    PharaohFloodplainSettings *flood_settings;
    int32_t *version; /* E945C0 */
    uint8_t *pending; /* BCA30C */
    PharaohMapSurfaceContext *surface;
    const int32_t *width,*height; /* BCA2D0, BCA2D4 */
    PharaohFloodBuildContext *flood_build;
    const int32_t *event_count; /* 785D70 */
    PharaohScenarioEvent *events; /* 785D74 */
    const PharaohRandomGeneratorContext *event_random; /* 0x00D3B364 */
    const int16_t *entry_x,*entry_y;
    const PharaohSceneMonumentAssets *assets;
    uint8_t *players; /* EA1870, stride 49D8 */
    const int32_t *player;
    const PharaohEmpireImagesContext *empire;
    PharaohEmpireHitObject *hit_objects; /* 77F748 */
    PharaohRouteResetRecord *route_views; /* first reset byte at 77DE6F */
    PharaohCityViewContext *view;
    const PharaohBuildingTypeRecord *buildings;
    const int32_t *highest_id;
    int32_t *type_b6_count; /* BCB9B0 */
    void *user;
    void (*update_map)(void *); /* 004860D0 */
} PharaohMapLoadResetContext;
void pharaoh_map_load_reset_live(PharaohMapLoadResetContext *c);
#endif
