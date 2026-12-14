#pragma once

#include "ui/UiTextLayout.h"
#include "ui/PanelFrame.h"
#include "rendering/Primitives.h"
#include "runtime/CityView.h"
#include "scenario/ScenarioInitCustom.h"

typedef struct CityMissionStatusContext {
    const UiTextLayoutContext *text;
    const BitmapFont *smallFont, *normalFont;
    const int32_t *smallFontId; /* 0x00F56F84 */
    const int32_t *normalFontId; /* 0x00F56F8C */
    GraphicsPrimitives *graphics;
    const PanelFrameNativeContext *panel;
    const CityViewState *view;
    const ScenarioPlayerRuntime *players; /* 0x00EA1870 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const int32_t *originX; /* 0x00E38DA8 */
    const int32_t *originY; /* 0x00E38DA4 */
    const uint8_t *royalTombTool; /* 0x006DE514, the royal tomb placement tool */
    const uint8_t *gamePaused; /* 0x00E38E60, the P key's pause byte */
    const int16_t *kingdomFixed; /* 0x00784B60, scenario metadata */
    const int32_t *pixelMode; /* 0x00E92DFC */
    const int32_t *timeLimit; /* 0x00784C48, scenario metadata survivalMode */
    const int32_t *survivalLimit; /* 0x00784C50, scenario metadata deadlineMode */
    const int32_t *deadlineYear; /* 0x0078D7B8 */
    const int32_t *currentYear; /* 0x0078D7BC */
    const int32_t *currentMonth; /* 0x0078D7C0 */
    const int32_t *allowAll; /* 0x00605A0C, the -debug every-building cell */
    const int32_t *debugStats; /* 0x00F53F70, read only here: no writer */
    const int32_t *debugEffect; /* 0x00605A00, -debug Ctrl+J */
    const int32_t *debugArgument; /* 0x00605A04, -debug Ctrl+H */
    const int32_t *debugGod; /* 0x00605A08, -debug Ctrl+G */
} CityMissionStatusContext;

/* Complete typed C native 0x0051F790. It reads the current player's
   happiness view, countdownActive and prosperityCap. */
void CityDrawMissionStatus(const CityMissionStatusContext *);
