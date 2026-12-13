#ifndef PHARAOH_PLATFORM_WINDOWS_CITY_CONSTRUCTION_H
#define PHARAOH_PLATFORM_WINDOWS_CITY_CONSTRUCTION_H

#include <stdint.h>

#include "pharaoh/platform/windows_startup_host.h"
#include "pharaoh/platform/windows_simulation.h"
#include "pharaoh/scenario/mission_scene.h"
#include "pharaoh/ui/city_ingame_dispatch.h"

/* Host owner of city-map selection, construction drag and commit. Saved state
   comes from the mission scene; transient cells are owned here or borrowed
   from the mission runtime. */
typedef struct PharaohWindowsCityConstruction PharaohWindowsCityConstruction;

/* Runtime cells already owned by the mission runtime (shared with its
   map input, building ghost and right-click cancel). */
typedef struct PharaohWindowsCityConstructionCells {
    int32_t *tool;
    int32_t *place_ok;
    int32_t *anchor_tile;
    int32_t *anchor_x,*anchor_y;
    int32_t *map_x,*map_y;
    uint8_t *selection_locked;
    uint32_t *drag_started;
    int32_t *start_x,*end_x,*start_y,*end_y;
    int32_t *ferry_state,*ferry_first_building;
    const int32_t *editor_active; /* 0x00605A3C */
    uint8_t *current_window;
    const uint8_t *game_paused; /* 0x00E38E60, the P key; locks the placement input */
} PharaohWindowsCityConstructionCells;

/* Returns NULL when the simulation or its message channel is not bound:
   the commit posts city warnings through that channel. */
PharaohWindowsCityConstruction *pharaoh_windows_city_construction_create(
    PharaohWindowsStartupHost *host,PharaohMissionScene *scene,
    PharaohWindowsSimulation *simulation,
    const PharaohWindowsCityConstructionCells *cells);
void pharaoh_windows_city_construction_destroy(PharaohWindowsCityConstruction *construction);
/* The construction cost 0x00BC9724 the placement preview leaves for the
   cost text 0x0043E1A0; NULL without a construction owner. */
uint32_t *pharaoh_windows_city_construction_preview_cost(
    PharaohWindowsCityConstruction *construction);
/* The DWORD scratch cells 0x00D3B4FC (x) and 0x00D3B4F8 (y), which the
   native-settlement pass 0x0046D480 shares with the construction alerts. */
void pharaoh_windows_city_construction_distance_cells(
    PharaohWindowsCityConstruction *construction, uint32_t **x, uint32_t **y);

/* The unit selection cells the map click (0x0040B630, 0x0040B6D0 and
   0x0040B790) writes before it opens a command window. All NULL without a
   construction owner. */
typedef struct PharaohWindowsUnitSelectionCells {
    int32_t *selected_legion;    /* 0x00BCB9C0 */
    int32_t *selected_warship;   /* 0x00D05704 */
    int32_t *warship_active;     /* 0x00D0570C */
    int32_t *selected_transport; /* 0x00D05700 */
    int32_t *transport_active;   /* 0x00D05708 */
} PharaohWindowsUnitSelectionCells;
PharaohWindowsUnitSelectionCells pharaoh_windows_city_construction_unit_selection(
    PharaohWindowsCityConstruction *construction);

/* The popup 0x00705704..0x00705718 the demolition question opens; until it is
   bound no tool has its dispatch. */
struct PharaohPopupWindowState;
void pharaoh_windows_city_construction_bind_popup(
    PharaohWindowsCityConstruction *construction, struct PharaohPopupWindowState *popup);

/* Fill the construction members shared by the build popup and sidebar. */
void pharaoh_windows_city_construction_bind_selection(
    PharaohWindowsCityConstruction *construction,
    PharaohCityBuildSelectionContext *selection);

/* Set selection/construction/drag/finish when the current tool has every
   commit owner bound. Other tools leave them NULL and the dispatcher keeps
   its legacy map path. Returns 1 when the members were set. */
int32_t pharaoh_windows_city_construction_bind_dispatch(
    PharaohWindowsCityConstruction *construction,
    PharaohCityIngameDispatchContext *dispatch);
/* The editor terrain owners of the paint 0x00478440 (elevation and tile
   refreshes); NULL before the construction is bound. */
struct PharaohEditorTerrainContext;
struct PharaohEditorTerrainContext *pharaoh_windows_city_construction_editor_terrain(
    PharaohWindowsCityConstruction *construction);

/* Fill the building ghost (0x0043B630) members for a bound tool; 0 leaves it
   unchanged. The caller still checks pharaoh_city_building_ghost_support. */
struct PharaohCityBuildingGhostContext;
int32_t pharaoh_windows_city_construction_bind_ghost(
    PharaohWindowsCityConstruction *construction,
    struct PharaohCityBuildingGhostContext *ghost,PharaohImageDrawContext *images);

/* Diagnostic: log tool changes, drag start and each commit (cost, placed
   count, highest building id) through LOSTTOMB_DIAGNOSTIC_LOG. */
void pharaoh_windows_city_construction_report(PharaohWindowsCityConstruction *construction);
/* Diagnostic runs: log an unhandled exception's address and return addresses. */
void pharaoh_windows_city_construction_install_crash_log(void);

/* 1 when tool has a complete commit binding (0 = no tool). */
int32_t pharaoh_windows_city_construction_tool_bound(int32_t tool);

#endif
