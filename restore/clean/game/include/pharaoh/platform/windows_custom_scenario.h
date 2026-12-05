#ifndef PHARAOH_PLATFORM_WINDOWS_CUSTOM_SCENARIO_H
#define PHARAOH_PLATFORM_WINDOWS_CUSTOM_SCENARIO_H

#include <stdint.h>

#include "pharaoh/platform/windows_startup_host.h"
#include "pharaoh/scenario/mission_scene.h"

/* Host owner of the custom-scenario load chain: 0x00540A10 (new-game setup),
   0x004DE820 (custom init), 0x004DE600 (map load) and 0x004D5820 (map file).
   It borrows the scene's storage and saved-game reader, so every native
   global the chain writes resolves to the cell the saved-game load uses. */
typedef struct PharaohWindowsCustomScenario PharaohWindowsCustomScenario;

typedef struct PharaohWindowsCustomScenarioInputs {
    PharaohWindowsStartupHost *host;
    PharaohMissionScene *scene;
    /* 0x00605A3C, the editor flag. The game never sets it; the chain reads
       it at five places and takes the editor arm only when it is 1. */
    const uint32_t *editor_mode;
} PharaohWindowsCustomScenarioInputs;

PharaohWindowsCustomScenario *pharaoh_windows_custom_scenario_create(
    const PharaohWindowsCustomScenarioInputs *inputs);
void pharaoh_windows_custom_scenario_destroy(
    PharaohWindowsCustomScenario *custom);

/* 0x004D5820 over the live scene: open "path" through the CRT, parse it
   with 0x004D4AE0 and, for mode 0, run the three map-asset steps. Returns 1
   when the file cannot be opened and 0 after parsing, as the native does. */
int32_t pharaoh_windows_custom_scenario_load_map_file(
    PharaohWindowsCustomScenario *custom, const char *path, int32_t mode);

#endif
