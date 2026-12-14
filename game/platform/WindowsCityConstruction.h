#pragma once

#include <stdint.h>

#include "platform/WindowsStartupHost.h"
#include "platform/WindowsSimulation.h"
#include "scenario/MissionScene.h"
#include "ui/CityIngameDispatch.h"

/* Host owner of city-map selection, construction drag and commit. Saved state
   comes from the mission scene; transient cells are owned here or borrowed
   from the mission runtime. */
typedef struct WindowsCityConstruction WindowsCityConstruction;

/* Runtime cells already owned by the mission runtime (shared with its
   map input, building ghost and right-click cancel). */
typedef struct WindowsCityConstructionCells {
    int32_t *tool;
    int32_t *placeOk;
    int32_t *anchorTile;
    int32_t *anchorX,*anchorY;
    int32_t *mapX,*mapY;
    uint8_t *selectionLocked;
    uint32_t *dragStarted;
    int32_t *startX,*endX,*startY,*endY;
    int32_t *ferryState,*ferryFirstBuilding;
    const int32_t *editorActive; /* 0x00605A3C */
    uint8_t *currentWindow;
    const uint8_t *gamePaused; /* 0x00E38E60, the P key; locks the placement input */
} WindowsCityConstructionCells;

/* Returns NULL when the simulation or its message channel is not bound:
   the commit posts city warnings through that channel. */
WindowsCityConstruction *WindowsCityConstructionCreate(
    WindowsStartupHost *host,MissionScene *scene,
    WindowsSimulation *simulation,
    const WindowsCityConstructionCells *cells);
void WindowsCityConstructionDestroy(WindowsCityConstruction *construction);
/* The construction cost 0x00BC9724 the placement preview leaves for the
   cost text 0x0043E1A0; NULL without a construction owner. */
uint32_t *WindowsCityConstructionPreviewCost(
    WindowsCityConstruction *construction);
/* The DWORD scratch cells 0x00D3B4FC (x) and 0x00D3B4F8 (y), which the
   native-settlement pass 0x0046D480 shares with the construction alerts. */
void WindowsCityConstructionDistanceCells(
    WindowsCityConstruction *construction, uint32_t **x, uint32_t **y);

/* The unit selection cells the map click (0x0040B630, 0x0040B6D0 and
   0x0040B790) writes before it opens a command window. All NULL without a
   construction owner. */
typedef struct WindowsUnitSelectionCells {
    int32_t *selectedLegion;    /* 0x00BCB9C0 */
    int32_t *selectedWarship;   /* 0x00D05704 */
    int32_t *warshipActive;     /* 0x00D0570C */
    int32_t *selectedTransport; /* 0x00D05700 */
    int32_t *transportActive;   /* 0x00D05708 */
} WindowsUnitSelectionCells;
WindowsUnitSelectionCells WindowsCityConstructionUnitSelection(
    WindowsCityConstruction *construction);

/* The popup 0x00705704..0x00705718 the demolition question opens; until it is
   bound no tool has its dispatch. */
struct PopupWindowState;
void WindowsCityConstructionBindPopup(
    WindowsCityConstruction *construction, struct PopupWindowState *popup);

/* Renew the copies of the map size after another city was read. */
void WindowsCityConstructionMapReady(WindowsCityConstruction *construction);

/* Fill the construction members shared by the build popup and sidebar. */
void WindowsCityConstructionBindSelection(
    WindowsCityConstruction *construction,
    CityBuildSelectionContext *selection);

/* Set selection/construction/drag/finish when the current tool has every
   commit owner bound. Other tools leave them NULL and the dispatcher keeps
   its legacy map path. Returns 1 when the members were set. */
int32_t WindowsCityConstructionBindDispatch(
    WindowsCityConstruction *construction,
    CityIngameDispatchContext *dispatch);
/* The editor terrain owners of the paint 0x00478440 (elevation and tile
   refreshes); NULL before the construction is bound. */
struct EditorTerrainContext;
struct EditorTerrainContext *WindowsCityConstructionEditorTerrain(
    WindowsCityConstruction *construction);

/* Fill the building ghost (0x0043B630) members for a bound tool; 0 leaves it
   unchanged. The caller still checks CityBuildingGhostSupport. */
struct CityBuildingGhostContext;
int32_t WindowsCityConstructionBindGhost(
    WindowsCityConstruction *construction,
    struct CityBuildingGhostContext *ghost,ImageDrawContext *images);

/* Diagnostic: log tool changes, drag start and each commit (cost, placed
   count, highest building id) through LOSTTOMB_DIAGNOSTIC_LOG. */
void WindowsCityConstructionReport(WindowsCityConstruction *construction);
/* Diagnostic runs: log an unhandled exception's address and return addresses. */
void WindowsCityConstructionInstallCrashLog(void);

/* 1 when tool has a complete commit binding (0 = no tool). */
int32_t WindowsCityConstructionToolBound(int32_t tool);
