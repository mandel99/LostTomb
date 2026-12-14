#pragma once

#include <stdint.h>

#include "editor/NumericDialog.h"
#include "simulation/FloodSettings.h"

typedef struct EditorNavigationState {
    int32_t buttonParameter;   /* 0x00D3B198 */
    int32_t *milestones;        /* 0x00784C98 */
    uint8_t *currentScreen;    /* 0x00E38DDA */
    uint8_t *redrawRequested;  /* 0x00E38DCA */
    EditorNumericDialog *numericDialog;
    FloodplainSettings *flood; /* 0x00D38360 */
    int16_t *startYear;        /* 0x007848D8 */
    int16_t *briefImage;       /* 0x00784B5E */
} EditorNavigationState;

/* Complete typed translations of native 0x00408C20, 0x00408CD0,
   0x00408F00, 0x00409390, 0x004093A0 and 0x004093D0. */
void EditorOpenFlood(EditorNavigationState *state);
void EditorOpenAllowedBuildings(
    EditorNavigationState *state);
void EditorOpenWinCriteria(EditorNavigationState *state);
void EditorOpenSettings(EditorNavigationState *state);
void EditorSettingsMilestone(EditorNavigationState *state);
void EditorSettingsStartYear(
    EditorNavigationState *state);
/* The flood screen's three cycling buttons. */
void EditorFloodCycleSeason(EditorNavigationState *state); /* 0x00408C30 */
void EditorFloodCycleDuration(EditorNavigationState *state); /* 0x00408C70 */
void EditorFloodCycleQuality(EditorNavigationState *state); /* 0x00408CB0 */
/* The settings screen's start year input, era toggle and briefing image. */
void EditorStartYearOpenInput(EditorNavigationState *state); /* 0x004093E0 */
void EditorStartYearToggleEra(EditorNavigationState *state); /* 0x00409410 */
void EditorBriefImageCycle(EditorNavigationState *state); /* 0x00409430 */

/* The editor's trade price buttons. */
typedef struct EditorTradePriceButtons {
    const int32_t *row;               /* 0x00D3B194 */
    const int32_t *buttonParameter;  /* 0x00D3B198: 0 buy, 1 sell */
    const int32_t *resources;         /* 0x005760BC, 36 resources */
    int32_t *prices;                  /* 0x005D2C48, {buy, sell} rows */
    const int32_t *defaultPrices;    /* 0x005D2D68, {buy, sell} rows */
    const int32_t *originX;          /* 0x00E38DA8 */
    const int32_t *originY;          /* 0x00E38DA4 */
    uint8_t *redrawRequested;        /* 0x00E38DCA */
    const void *noOperation;         /* the empty popup callback, native 0051F780 */
    void *userData;
    int32_t (*sells)(void *, int32_t resource);                           /* 0x00443A80 */
    int32_t (*buys)(void *, int32_t resource);                            /* 0x00443AD0 */
    void (*openPopup)(void *, int32_t key, const void *callback, int32_t mode); /* 0x004264D0 */
    void (*numericShow)(void *userData, int32_t x, int32_t y,          /* 0x00403790 */
        int32_t width, uint8_t *target8, int16_t *target16, int32_t *target32,
        int32_t mode);
} EditorTradePriceButtons;

void EditorTradePriceEdit(const EditorTradePriceButtons *b); /* 0x0040CE70 */
void EditorTradePricesReset(const EditorTradePriceButtons *b); /* 0x0040CEF0 */
