#pragma once

#include <stdint.h>

#include "platform/WindowsStartupHost.h"
#include "scenario/MissionScene.h"
#include "platform/WindowsSimulation.h"
#include "platform/WindowsCityConstruction.h"

/* Host owner of the custom-scenario load chain: 0x00540A10 (new-game setup),
   0x004DE820 (custom init), 0x004DE600 (map load) and 0x004D5820 (map file).
   It borrows the scene's storage and saved-game reader, so every native
   global the chain writes resolves to the cell the saved-game load uses. */
typedef struct WindowsCustomScenario WindowsCustomScenario;

typedef struct WindowsCustomScenarioInputs {
    WindowsStartupHost *host;
    MissionScene *scene;
    /* 0x00605A3C, the editor flag (the host's one cell). The replay row
       clears it before this chain, which reads it at five places and takes
       the editor arm only when it is 1. */
    const uint32_t *editorMode;
    /* The owners of 0x004BBC10, 0x004BB3F0, 0x0046D480 and 0x004860D0, and
       of the scratch cells 0x00D3B4FC/0x00D3B4F8. */
    WindowsSimulation *simulation;
    WindowsCityConstruction *construction;
    /* 0x0046FA40 over the grids the mission runtime owns. */
    void *runtime;
    void (*resetGrids)(void *runtime);
    /* The runtime's cells: the construction tool 0x006059E8 and the debug
       toggles 0x0078D7D4, 0x0078D7D8 and 0x0078D7DC. */
    int32_t *constructionTool;
    uint32_t *debugWalker, *debugBuilding, *debugEvolution;
    uint8_t *victoryCheated; /* 0x00E38DD7, owned by the mission runtime */
} WindowsCustomScenarioInputs;

WindowsCustomScenario *WindowsCustomScenarioCreate(
    const WindowsCustomScenarioInputs *inputs);
/* 1 when every cell and owner of the chain resolved. */
int32_t WindowsCustomScenarioBound(const WindowsCustomScenario *custom);
void WindowsCustomScenarioDestroy(
    WindowsCustomScenario *custom);
/* 0x00444270: the editor loads slot `slot` (0..39) of the empire file
   Pharaoh2.emp and writes it back as the current slot (0x004444E0). It
   rewrites that file. */
void WindowsCustomScenarioEmpireLoadSlot(void *custom, int32_t slot);
/* The cheat prompt text 0x007027EC this owner resets. NULL without an owner. */
char *WindowsCustomScenarioCheatText(WindowsCustomScenario *custom);

/* 0x004D5820 over the live scene: open "path" through the CRT, parse it
   with 0x004D4AE0 and, for mode 0, run the three map-asset steps. Returns 1
   when the file cannot be opened and 0 after parsing, as the native does. */
int32_t WindowsCustomScenarioLoadMapFile(
    WindowsCustomScenario *custom, const char *path, int32_t mode);

/* 0x004DE600, the custom map load: read "maps\<name>.map" for the name in
   0x00E37078 and rebuild the map state around it. */
void WindowsCustomScenarioLoadMap(WindowsCustomScenario *custom);

/* The map file's chunk table 0x005E17D8 in the form the short save 0x004D5520
   writes it, over the same scene destinations the map load reads into; the
   name cell 0x005E17C4 its first chunk writes and the "MAPS" 0x005E17CC the
   save copies there. 0 when the chain is unbound. */
enum { WindowsMapChunks = 24 };
struct ScenarioWriteChunkLive;
int32_t WindowsCustomScenarioMapWriteTable(WindowsCustomScenario *custom,
    struct ScenarioWriteChunkLive chunks[WindowsMapChunks],
    uint8_t **formatName, const uint8_t **formatSource);

/* 0x004DE820, the custom-scenario init: 0x004DE600, then the exit, quake,
   funds, years, climate, empire cities and scroll of the new city. */
void WindowsCustomScenarioInit(WindowsCustomScenario *custom);

/* 0x00540A10, the new-game setup 0x005405B0 calls for a custom scenario:
   reset the city, then 0x004DE820. Returns 0, and does nothing, when the
   chain is not bound or the editor flag 0x00605A3C is set. */
int32_t WindowsCustomScenarioSetup(WindowsCustomScenario *custom);

/* The New map choice of the editor's select list 0x00403950: the map reset
   0x004DE430 for `size`, then with editorRecords the trader records
   0x00444B10 and the reserved walkers 0x004BB090. 0 when unbound. */
int32_t WindowsCustomScenarioEditorNewMap(WindowsCustomScenario *custom,
    int32_t size, int32_t editorRecords);
