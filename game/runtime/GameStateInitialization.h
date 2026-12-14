#pragma once

#include <stdint.h>

#include "runtime/TextInputState.h"
#include "runtime/CityWarningClear.h"
#include "runtime/CityView.h"
#include "runtime/MapRing.h"
#include "runtime/RandomGenerator.h"

enum {
    StartupTextFieldScenarioName = 1,
    StartupTextFieldFileDialogName = 2,
    StartupTextFieldMapName = 4,
    StartupTextFieldEntry5 = 5,
    StartupTextFieldEntry6 = 6,
    StartupTextFieldCheat = 7
};

/* The eight globals 0x00540B50 clears live at eight native addresses that
   belong to different owners here (the simulation, the saved scene, the
   city view), so each is held as its own cell rather than copied into one
   record. A NULL cell is one the caller does not carry. */
typedef struct GameStateInitState {
    uint8_t *victoryState;          /* BYTE 0x00E38DD9 */
    int32_t *unusedStateFlag;            /* 0x00E38E50 */
    int32_t *debugInvalid;            /* 0x00E38E54 */
    int32_t *debugEvolution;      /* 0x0078D7DC */
    int32_t *debugBuilding;      /* 0x0078D7D8 */
    int32_t *debugWalker;      /* 0x0078D7D4 */
    int32_t *cityViewOrientation;  /* 0x00E94E04, then 0x00430530(0, 1) */
    int32_t *mapViewOrientation;   /* 0x00BCA2E0 */
    /* The saved camera 0x004DE080 clamps. NULL when the caller keeps one
       camera: the start position then goes to the view camera. */
    int32_t *savedCameraX;         /* 0x00BCA2BC */
    int32_t *savedCameraY;         /* 0x00BCA2C0 */
} GameStateInitState;

typedef struct GameStateInitTextBuffers {
    char *playerNameBuffer;
    char *fileDialogName;
    char *scenarioMapName;
    char *mapTitleBuffer;
    char *mapDescriptionBuffer;
    char *cheatInputText;
} GameStateInitTextBuffers;

typedef struct GameStateInitContext {
    const GameStateInitState *state;
    const GameStateInitTextBuffers *textBuffers;
    TextInputState *textInputState;
    const CityWarningClearContext *cityWarningClear;
    const MapRingInitContext *mapRing;
    CityViewContext *cityView;
    const RandomGeneratorContext *randomGenerator;
    int32_t viewportMode;
    uint32_t textFormatPrimary;
    uint32_t textFormatSecondary;
} GameStateInitContext;

void GameStateInitialize(const GameStateInitContext *context);
