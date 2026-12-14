#pragma once
#include "ui/UiTextLayout.h"
#include "ui/PanelFrame.h"
#include "ui/BuildingInfoDrawLive.h"
#include "ui/BitmapFont.h"

typedef struct ScenarioGeneralPanelLiveState {
    const volatile int32_t *originX, *originY; /* 0x00E38DA8, 0x00E38DA4 */
    const volatile int32_t *focus; /* 0x007056C8 */
    const volatile int32_t *normalFont, *titleFont; /* 0x00F56F8C, 0x00F56FB4 */
    const volatile int16_t *scenarioKind, *startYear; /* 0x00784B62, 0x007848D8 */
    const volatile int32_t *initialFunds; /* 0x007848F8 */
    const volatile int32_t *bailoutAmount; /* 0x00784C94 */
    const volatile int32_t *yearOffsets; /* 0x00784C98, 3 dwords */
    const volatile int32_t *debtInterestRate; /* 0x00784DDC */
    const volatile int32_t *currentPharaoh, *playerTitle; /* 0x00784F08, 0x00784F0C */
    volatile int32_t *textWidth; /* 0x00E20778; aliases text drawing state */
    const char *numberSuffix; /* 0x0057C048 */
    const PanelFrameNativeContext *panel;
    const UiTextLayoutContext *text;
    const InfoLayoutDrawContext *border;
    const BitmapTextCenteredNativeContext *number;
    BitmapTextDrawState *drawing;
    TextSelection *selection;
    char *scratchText; /* shared 256-byte formatter buffer */
    const BitmapFont *(*fontById)(void *user, int32_t id); /* pure asset lookup */
    void *user;
} ScenarioGeneralPanelLiveState;
void ScenarioGeneralPanelLive(const ScenarioGeneralPanelLiveState *c); /* 0x00532920 */
