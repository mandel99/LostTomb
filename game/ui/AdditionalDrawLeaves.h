#pragma once
#include <stdint.h>
#include <stddef.h>
#include "ui/BuildingInfoDrawLive.h"
#include "rendering/Primitives.h"
#include "ui/UiTextLayout.h"
#include "ui/BitmapFont.h"
#include "scenario/PlayerRecord.h"

typedef struct AdditionalBorderBindings {
    const CityRecord *players; /* 0x00EA1870 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const int32_t *flag; /* 0x007056C8 */
    const int32_t *redrawCount; /* 0x00F53F48 */
    const int32_t *xA; /* 0x00EADD90 */
    const int32_t *yA; /* 0x00EADD8C */
    const int32_t *xB; /* 0x00F53F0C */
    const int32_t *yB; /* 0x00F53F08 */
    const int32_t *originX; /* 0x00E38DA8 */
    const int32_t *originY; /* 0x00E38DA4 */
    const InfoLayoutDrawContext *border;
} AdditionalBorderBindings;
typedef struct RaisedButtonBindings {
    int32_t *textFlag; /* 0x00E20778 */
    const int32_t *height; /* 0x00E38DAC */
    const int32_t *originX; /* 0x00E38DA8 */
    const int32_t *originY; /* 0x00E38DA4 */
    const int32_t *fontId; /* 0x00F56F8C */
    const BitmapFont *font;
    const UiTextLayoutContext *text;
    GraphicsPrimitives *graphics;
} RaisedButtonBindings;

/* 0x00516020 */
void InfoDrawPrimaryBorder(const AdditionalBorderBindings *c);
/* 0x005292B0 */
void InfoDrawSecondaryBorder(const AdditionalBorderBindings *c);
/* 0x0052F850 */
void UiDrawRaisedLanguageButton(const RaisedButtonBindings *c);
