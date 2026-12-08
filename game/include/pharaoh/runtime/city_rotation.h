#ifndef PHARAOH_RUNTIME_CITY_ROTATION_H
#define PHARAOH_RUNTIME_CITY_ROTATION_H

#include "pharaoh/runtime/city_view.h"
#include "pharaoh/runtime/city_warning.h"
#include "pharaoh/map/native_leaf_queries.h"
#include "pharaoh/map/rotated_buildings.h"
#include "pharaoh/scenario/scene_routing.h"
#include "pharaoh/walker/tile_chain.h"

typedef struct PharaohCityRotationWalkerContext {
    PharaohWalkerTileChainContext *tile_chain;
    const PharaohBuildingTypeRecord *buildings;
    int16_t *slot_walkers; /* same live slot bank as004B3250 */
    const uint8_t *marked_tiles; /* 0x00EBAB20, BYTE per map tile */
    const volatile int32_t *origin; /* 0x00BCA2D8 */
    const volatile int32_t *width; /* 0x00BCA2D0 */
    const volatile int32_t *height; /* 0x00BCA2D4 */
    const volatile uint32_t *current_walker; /* 0x00D056F8, not the scan ID */
    int32_t *search_tile; /* 0x00BC9768 */
    int32_t *result_x; /* 0x00D3B4E4, same cells as rotation */
    int32_t *result_y; /* 0x00D3B4E0 */
} PharaohCityRotationWalkerContext;

typedef struct PharaohCityRotationContext {
    PharaohCityViewContext *view;
    int32_t *city_orientation;      /* 0x00E94E04, saved in chunk 33 */
    int32_t *map_orientation;       /* 0x00BCA2E0 */
    const volatile uint32_t *button_parameter; /* 0x00D3B198 */
    uint32_t *bridge_turn;          /* 0x00BC96C8 */
    uint32_t *undo_available;       /* 0x00BC9694 */
    uint8_t *redraw_requested;      /* 0x00E38DCA, BYTE */
    int32_t *result_x;              /* 0x00D3B4E4 */
    int32_t *result_y;              /* 0x00D3B4E0 */
    PharaohMapSurfaceContext *surface;
    const PharaohNativeMapLeafContext *map_leaf;
    PharaohRotatedBuildingContext *rotated_buildings;
    PharaohSceneRouting *routing;
    PharaohCityRotationWalkerContext *walker_repair;
    PharaohCityWarningContext *warning;
} PharaohCityRotationContext;

/* All referenced objects/pools are borrowed live storage. The map leaf's
 * corner_rotation/bridge_turn alias city_orientation/bridge_turn. Surface
 * orientation and warning orientation alias map_orientation; every projection
 * consumer uses view->projection. The result cells alias walker_repair's.
 * Existing rotated-image providers must be bound to the actual complete C
 * adapters and their initialized scene/asset contexts, never substitute ops.
 * No operation is skipped when a required pointer/provider is unavailable. */
void pharaoh_city_view_rotate_left(PharaohCityRotationContext *context); /*00430B20*/
void pharaoh_city_view_rotate_right(PharaohCityRotationContext *context); /*00430BE0*/
void pharaoh_city_rotation_repair_sentries(PharaohCityRotationWalkerContext *context); /*00497B90*/
void pharaoh_city_rotation_rebuild(PharaohCityRotationContext *context); /*0047D6E0*/
void pharaoh_city_rotate_command(PharaohCityRotationContext *context); /*00409EB0*/

#endif
