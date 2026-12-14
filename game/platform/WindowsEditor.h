#pragma once

#include <stdint.h>
#include "editor/EmpireEditorToolIds.h"
#include "editor/SelectList.h"
#include "editor/PopupActions.h"
#include "ui/GenericButtonInput.h"
#include "map/FertilityRegion.h"
#include "map/FertilityRefreshAll.h"

/* The map editor's process cells, which the front menu's Mission Editor row
   0x00418051 puts in use with the editor DWORD 0x00605A3C. The game main
   0x00413ED0 starts the tool at 0 and the brush at 2. */
typedef struct WindowsEditorCellsContext {
    int32_t tool;           /* 0x00605A30, the sidebar tool category */
    int32_t brushSize;     /* 0x00605A34 */
    int32_t preview;        /* 0x00605A38, the map preview of the sidebar */
    int32_t entryPoint;    /* 0x00605A2C */
    int32_t invasionPoint; /* 0x00605A28 */
    int32_t specialPoint;  /* 0x00605A24 */
    int32_t otherPoint;    /* 0x00605A20 */
    int32_t riverPoint;    /* 0x00605A1C */
    /* The paint setters' flags: 0x00BC9730 (the tile was blocked or of the
       same kind) and 0x00BC972C (the terrain changed). */
    uint32_t paintBlocked, paintChanged;
    /* The empire editor (window 0x15). */
    int32_t empireTool;        /* 0x00775928, EmpireEditorToolContext */
    int32_t empireAddKind;    /* 0x00775920, the kind a new object takes */
    int32_t empireImage;       /* 0x00775924, the selected object's image */
    int32_t empireObject;      /* 0x0077591C, the selected object */
    int32_t empireNextObject; /* 0x00775918, the first free object slot (0x00442500) */
    int32_t empireRoute;       /* 0x005D2A30, the selected route (1 at start) */
    int32_t empireRouteDirty; /* 0x005D2A2C (1 at start) */
    int32_t empireRoutePoint; /* 0x005E1DB0, the dragged route point (-1) */
    int32_t empireClickDelay; /* 0x00E38DDC, frames before a selected object reacts */
    int32_t empireListSlot;   /* 0x00605990, the resource row a list edits */
    uint32_t empireListPrevious; /* 0x00605794, that row's resource before the list */
    /* 0x00705650: the selected city's traded resources of window 0x24, as
       0x00408540 lists them (unused entries 0xFFFFFFFF). */
    uint32_t empireTradeResources[16];
} WindowsEditorCellsContext;


WindowsEditorCellsContext *WindowsEditorCells(void);

/* The paint 0x00478440 that the editor's map drag (0x00405D90) runs for its
   terrain tools; its other cells are the construction's drag cells. */
struct WindowsStartupHost;
struct MissionScene;
struct WindowsSimulation;
struct EditorTerrainContext;
typedef struct WindowsEditorPaintInputs {
    struct WindowsStartupHost *host;
    struct MissionScene *scene;
    struct WindowsSimulation *simulation;
    struct EditorTerrainContext *terrainRefresh;
    const int32_t *tool;         /* 0x006059E8 */
    const uint32_t *anchorTile; /* 0x00BCA300 */
} WindowsEditorPaintInputs;
/* Paints map tile x,y. Returns 0, and logs once, while an owner is missing. */
int32_t WindowsEditorPaint(const WindowsEditorPaintInputs *inputs,
    int32_t x, int32_t y);

/* The whole-map fertility refresh 0x00489030 over the region refresh
   0x00488E90 of the scene, as the map save 0x004D5520 runs it. 0 while the
   scene's surface or the simulation's desirability rings are missing. */
typedef struct WindowsEditorFertility {
    FertilityRegionContext region;
    FertilityRefreshContext all;
} WindowsEditorFertility;
int32_t WindowsEditorBindFertility(WindowsEditorFertility *fertility,
    struct WindowsStartupHost *host, struct MissionScene *scene,
    struct WindowsSimulation *simulation);

/* The select list 0x00403C00 (windows 0x0F and 0x48) and the cells its
   choose action 0x00403950 reads. */
typedef struct WindowsEditorSelectListContext {
    int32_t x, y;                 /* 0x00605954, 0x0060594C */
    int32_t count, rows, columns; /* 0x00605948, 0x00605950, 0x006057EC */
    int32_t languageGroup;       /* 0x00605944 */
    int32_t textBase;            /* 0x00605940 */
    uint8_t *target8;             /* 0x00605930 */
    int16_t *target16;            /* 0x00605934 */
    int32_t *target32;            /* 0x00605938 */
    int32_t use, targetKind;     /* 0x0060593C, 0x0060592C */
    uint8_t heading;              /* 0x006057F0 */
    EditorSelectAction *onChoose; /* 0x00605A50 */
    uint32_t previousWindow;     /* 0x00605958 */
    uint32_t windowRefreshInterval; /* 0x00E38DDC */
    int32_t hasFooter, footerEntry; /* 0x00605A58, 0x00605A54 */
    int32_t newMapSize;         /* 0x00605A18 */
    int32_t items[EditorSelectListCapacity]; /* 0x006057F4 */
    /* 0x00704DC8: the open writes the list records; the input reads the
       same bytes as generic buttons. */
    union {
        EditorSelectButton select[EditorSelectListCapacity];
        GenericButton generic[EditorSelectListCapacity];
    } buttons;
} WindowsEditorSelectListContext;
WindowsEditorSelectListContext *WindowsEditorSelectList(void);
/* 0x00403C00 over the cells. A request with a completion action (a native
   callback address) is logged and not opened: such callers pass their host
   action to the second form, which the choose 0x00403950 runs once. */
void WindowsEditorSelectListOpen(uint8_t *currentWindow,
    const SelectionPopupRequest *request);
void WindowsEditorSelectListOpenAction(uint8_t *currentWindow,
    const SelectionPopupRequest *request, EditorSelectAction *onChoose);
/* The New map choice's owner (0x004DE430, then 0x00444B10 and 0x004BB090
   when editorRecords): the custom-scenario host binds it while it lives. */
typedef int32_t (*WindowsEditorNewMapContext)(void *owner, int32_t size, int32_t editorRecords);
void WindowsEditorBindNewMap(void *owner, WindowsEditorNewMapContext run);
/* Runs the bound owner; 0 when none is bound or it is unresolved. */
int32_t WindowsEditorNewMap(int32_t size, int32_t editorRecords);
int32_t WindowsEditorNewMapBound(void);
