#ifndef PHARAOH_PLATFORM_WINDOWS_EDITOR_H
#define PHARAOH_PLATFORM_WINDOWS_EDITOR_H

#include <stdint.h>
#include "pharaoh/editor/select_list.h"
#include "pharaoh/editor/popup_actions.h"
#include "pharaoh/ui/generic_button_input.h"
#include "pharaoh/map/fertility_region.h"
#include "pharaoh/map/fertility_refresh_all.h"

/* The map editor's process cells, which the front menu's Mission Editor row
   0x00418051 puts in use with the editor DWORD 0x00605A3C. The game main
   0x00413ED0 starts the tool at 0 and the brush at 2. */
typedef struct PharaohWindowsEditorCells {
    int32_t tool;           /* 0x00605A30, the sidebar tool category */
    int32_t brush_size;     /* 0x00605A34 */
    int32_t preview;        /* 0x00605A38, the map preview of the sidebar */
    int32_t entry_point;    /* 0x00605A2C */
    int32_t invasion_point; /* 0x00605A28 */
    int32_t special_point;  /* 0x00605A24 */
    int32_t other_point;    /* 0x00605A20 */
    int32_t river_point;    /* 0x00605A1C */
    /* The paint setters' flags: 0x00BC9730 (the tile was blocked or of the
       same kind) and 0x00BC972C (the terrain changed). */
    uint32_t paint_blocked, paint_changed;
    /* The empire editor (window 0x15). */
    int32_t empire_tool;        /* 0x00775928, PharaohEmpireEditorTool */
    int32_t empire_add_kind;    /* 0x00775920, the kind a new object takes */
    int32_t empire_image;       /* 0x00775924, the selected object's image */
    int32_t empire_object;      /* 0x0077591C, the selected object */
    int32_t empire_next_object; /* 0x00775918, the first free object slot (0x00442500) */
    int32_t empire_route;       /* 0x005D2A30, the selected route (1 at start) */
    int32_t empire_route_dirty; /* 0x005D2A2C (1 at start) */
    int32_t empire_route_point; /* 0x005E1DB0, the dragged route point (-1) */
    int32_t empire_click_delay; /* 0x00E38DDC, frames before a selected object reacts */
    int32_t empire_list_slot;   /* 0x00605990, the resource row a list edits */
    uint32_t empire_list_previous; /* 0x00605794, that row's resource before the list */
    /* 0x00705650: the selected city's traded resources of window 0x24, as
       0x00408540 lists them (unused entries 0xFFFFFFFF). */
    uint32_t empire_trade_resources[16];
} PharaohWindowsEditorCells;

/* The empire editor's tools (0x00775928) as the tool buttons 0x005C3268 set them. */
typedef enum PharaohEmpireEditorTool {
    EmpireEditorToolObjects = 1, EmpireEditorToolObjectSelected = 2,
    EmpireEditorToolNone = 4, EmpireEditorToolNewRoute = 14, EmpireEditorToolRoutes = 15
} PharaohEmpireEditorTool;

PharaohWindowsEditorCells *pharaoh_windows_editor_cells(void);

/* The paint 0x00478440 that the editor's map drag (0x00405D90) runs for its
   terrain tools; its other cells are the construction's drag cells. */
struct PharaohWindowsStartupHost;
struct PharaohMissionScene;
struct PharaohWindowsSimulation;
struct PharaohEditorTerrainContext;
typedef struct PharaohWindowsEditorPaintInputs {
    struct PharaohWindowsStartupHost *host;
    struct PharaohMissionScene *scene;
    struct PharaohWindowsSimulation *simulation;
    struct PharaohEditorTerrainContext *terrain_refresh;
    const int32_t *tool;         /* 0x006059E8 */
    const uint32_t *anchor_tile; /* 0x00BCA300 */
} PharaohWindowsEditorPaintInputs;
/* Paints map tile x,y. Returns 0, and logs once, while an owner is missing. */
int32_t pharaoh_windows_editor_paint(const PharaohWindowsEditorPaintInputs *inputs,
    int32_t x, int32_t y);

/* The whole-map fertility refresh 0x00489030 over the region refresh
   0x00488E90 of the scene, as the map save 0x004D5520 runs it. 0 while the
   scene's surface or the simulation's desirability rings are missing. */
typedef struct PharaohWindowsEditorFertility {
    PharaohFertilityRegionContext region;
    PharaohFertilityRefreshContext all;
} PharaohWindowsEditorFertility;
int32_t pharaoh_windows_editor_bind_fertility(PharaohWindowsEditorFertility *fertility,
    struct PharaohWindowsStartupHost *host, struct PharaohMissionScene *scene,
    struct PharaohWindowsSimulation *simulation);

/* The select list 0x00403C00 (windows 0x0F and 0x48) and the cells its
   choose action 0x00403950 reads. */
typedef struct PharaohWindowsEditorSelectList {
    int32_t x, y;                 /* 0x00605954, 0x0060594C */
    int32_t count, rows, columns; /* 0x00605948, 0x00605950, 0x006057EC */
    int32_t language_group;       /* 0x00605944 */
    int32_t text_base;            /* 0x00605940 */
    uint8_t *target8;             /* 0x00605930 */
    int16_t *target16;            /* 0x00605934 */
    int32_t *target32;            /* 0x00605938 */
    int32_t use, target_kind;     /* 0x0060593C, 0x0060592C */
    uint8_t heading;              /* 0x006057F0 */
    PharaohEditorSelectAction *on_choose; /* 0x00605A50 */
    uint32_t previous_window;     /* 0x00605958 */
    uint32_t window_refresh_interval; /* 0x00E38DDC */
    int32_t has_footer, footer_entry; /* 0x00605A58, 0x00605A54 */
    int32_t new_map_size;         /* 0x00605A18 */
    int32_t items[PHARAOH_EDITOR_SELECT_LIST_CAPACITY]; /* 0x006057F4 */
    /* 0x00704DC8: the open writes the list records; the input reads the
       same bytes as generic buttons. */
    union {
        PharaohEditorSelectButton select[PHARAOH_EDITOR_SELECT_LIST_CAPACITY];
        PharaohGenericButton generic[PHARAOH_EDITOR_SELECT_LIST_CAPACITY];
    } buttons;
} PharaohWindowsEditorSelectList;
PharaohWindowsEditorSelectList *pharaoh_windows_editor_select_list(void);
/* 0x00403C00 over the cells. A request with a completion action (a native
   callback address) is logged and not opened: such callers pass their host
   action to the second form, which the choose 0x00403950 runs once. */
void pharaoh_windows_editor_select_list_open(uint8_t *current_window,
    const PharaohSelectionPopupRequest *request);
void pharaoh_windows_editor_select_list_open_action(uint8_t *current_window,
    const PharaohSelectionPopupRequest *request, PharaohEditorSelectAction *on_choose);
/* The New map choice's owner (0x004DE430, then 0x00444B10 and 0x004BB090
   when editor_records): the custom-scenario host binds it while it lives. */
typedef int32_t (*PharaohWindowsEditorNewMap)(void *owner, int32_t size, int32_t editor_records);
void pharaoh_windows_editor_bind_new_map(void *owner, PharaohWindowsEditorNewMap run);
/* Runs the bound owner; 0 when none is bound or it is unresolved. */
int32_t pharaoh_windows_editor_new_map(int32_t size, int32_t editor_records);
int32_t pharaoh_windows_editor_new_map_bound(void);

#endif
