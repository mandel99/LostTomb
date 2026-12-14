#pragma once
#include "runtime/CityView.h"
#include "rendering/Primitives.h"
#include "scenario/ScenarioInitCustom.h"
#include "ui/BitmapFont.h"

typedef struct PlacementCostContext {
    const CityViewContext *city;
    const CityMapBounds *bounds;
    const int32_t *active, *tileX, *tileY, *hidden; /* 0x00BCA300, 0x00BCA304, 0x00BCA308, 0x00E38DCC */
    int32_t *cost; /* 0x00BC9724 */
    const ScenarioPlayerRuntime *players; /* 0x00EA1870 */
    const int32_t *currentPlayer, *screenWidth, *screenHeight, *fontImage; /* 0x00EAAC28, 0x00E38DB0, 0x00E38DAC, 0x00F56F84 */
    SpriteClipState *clip; /* actual bounds shared by the glyph provider */
    const BitmapFont *font;
    BitmapTextDrawState *text;
    char *numberText; /* actual native 256-byte formatter buffer */
} PlacementCostContext;

/* Complete native0043E1A0. Clip/font/text storage must be the live shared state. */
void PlacementCostDraw(const PlacementCostContext *context);
