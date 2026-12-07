#ifndef PHARAOH_BUILDING_KINGDOM_ACCESS_H
#define PHARAOH_BUILDING_KINGDOM_ACCESS_H

#include "pharaoh/map/building_access_queries.h"
#include "pharaoh/map/access_routing.h"
#include "pharaoh/map/surface_tiles.h"
#include "pharaoh/scenario/scene_routing.h"
#include "pharaoh/runtime/city_view.h"

typedef uint8_t (*PharaohBuildingAccessPositionFunction)(void *user_data,
    int32_t building, int32_t *x, int32_t *y);

/* The monument access-position finders write the result cells 0x00D3B4E4
   and 0x00D3B4E0. The sun temple and mausoleum finders are cdecl; the others
   are methods of the monument objects named after their addresses. */
typedef struct PharaohBuildingAccessOperations {
    void *user_data;
    PharaohBuildingAccessPositionFunction sun_temple_position; /* 0x00542F40 */
    PharaohBuildingAccessPositionFunction library_position;    /* 0x0040EB90, 0x006FD5D8 */
    PharaohBuildingAccessPositionFunction entrance_position;   /* 0x00401AF0, 0x006DE650 */
    PharaohBuildingAccessPositionFunction caesareum_position;  /* 0x00417490, 0x006FD368 */
    PharaohBuildingAccessPositionFunction lighthouse_position; /* 0x004E6AE0, 0x006DE548 */
    PharaohBuildingAccessPositionFunction mausoleum_position;  /* 0x004E0C50 */
    PharaohBuildingAccessPositionFunction small_tomb_position; /* 0x00545A30, 0x006F9320 */
    PharaohBuildingAccessPositionFunction medium_tomb_position; /* 0x00558F00, 0x006F5648 */
    PharaohBuildingAccessPositionFunction large_tomb_position; /* 0x00556230, 0x006DE9E0 */
    PharaohBuildingAccessPositionFunction grand_tomb_position; /* 0x0054F8A0, 0x006E9188 */
    void (*displace_house)(void *, int32_t player, int32_t x, int32_t y,
        int32_t population); /* 00459020 */
    void (*post_problem)(void *, int32_t message, int32_t a, int32_t b); /* 004E2970 */
    void (*post_message)(void *, int32_t message, int32_t a, int32_t tile,
        int32_t b, int32_t c); /* 004E0CF0 */
    void (*remove_special)(void *, int32_t building); /* 004C03D0 */
    void (*remove_footprint)(void *, int32_t building, int32_t x, int32_t y,
        int32_t width, int32_t height); /* 0047C2B0 */
    void (*clear_farm_tiles)(void *, int32_t building, int32_t kind); /* 0043FD00 */
    void (*explosion_cloud)(void *, int32_t x, int32_t y, int32_t size,
        int32_t mode); /* 0048C0E0 */
    void (*clear_parts)(void *, int32_t building, int32_t mode); /* 004695D0 */
    void (*refresh_water)(void *, int32_t x0, int32_t y0, int32_t x1,
        int32_t y1, int32_t mode); /* 00516F90 */
    void (*refresh_citizen)(void *, int32_t x0, int32_t y0, int32_t x1,
        int32_t y1); /* 005173A0 */
} PharaohBuildingAccessOperations;

typedef struct PharaohBuildingAccessContext {
    PharaohBuildingTypeRecord *buildings;
    const int32_t *highest_id;     /* 0x0078D790 */
    const int32_t *current_player; /* 0x00EAAC28 */
    PharaohScenarioPlayerRuntime *players;
    PharaohRoadAccessMap *access;
    const PharaohSpecialEntryMap *pyramid;
    PharaohAccessRepairMap *repair;
    PharaohSceneRouting *routes;
    PharaohMapSurfaceContext *surface;
    PharaohCityViewContext *view;
    uint32_t *event_popup;         /* 0x00E950DC */
    uint32_t *removal_undo;        /* 0x00BC9694 */
    const PharaohBuildingAccessOperations *operations;
} PharaohBuildingAccessContext;

/* Native00458270 and00457AF0, with mandatory typed child boundaries above.
 * Binding them requires their real C children; no IL or fallback is supplied. */
void pharaoh_building_remove_highest_serial(PharaohBuildingAccessContext *c);
void pharaoh_building_update_kingdom_access(PharaohBuildingAccessContext *c);
void pharaoh_saved_game_bind_kingdom_access_step(
    PharaohSavedGameInitializeOperations *ops, PharaohBuildingAccessContext *c);

/* Complete two-child native00430CD0. */
void pharaoh_city_view_focus_tile(PharaohCityViewContext *view, int32_t tile,
    int32_t *result_x, int32_t *result_y);

#endif
