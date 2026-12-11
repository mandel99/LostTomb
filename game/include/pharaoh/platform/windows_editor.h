#ifndef PHARAOH_PLATFORM_WINDOWS_EDITOR_H
#define PHARAOH_PLATFORM_WINDOWS_EDITOR_H

#include <stdint.h>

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
} PharaohWindowsEditorCells;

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

#endif
