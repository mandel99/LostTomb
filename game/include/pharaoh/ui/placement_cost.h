#ifndef PHARAOH_UI_PLACEMENT_COST_H
#define PHARAOH_UI_PLACEMENT_COST_H
#include "pharaoh/runtime/city_view.h"
#include "pharaoh/rendering/primitives.h"
#include "pharaoh/scenario/scenario_init_custom.h"
#include "pharaoh/ui/bitmap_font.h"

typedef struct PharaohPlacementCostContext {
    const PharaohCityViewContext *city;
    const PharaohCityMapBounds *bounds;
    const int32_t *active, *tile_x, *tile_y, *hidden; /* 0x00BCA300, 0x00BCA304, 0x00BCA308, 0x00E38DCC */
    int32_t *cost; /* 0x00BC9724 */
    const PharaohScenarioPlayerRuntime *players; /* 0x00EA1870 */
    const int32_t *current_player, *screen_width, *screen_height, *font_image; /* 0x00EAAC28, 0x00E38DB0, 0x00E38DAC, 0x00F56F84 */
    PharaohSpriteClipState *clip; /* actual bounds shared by the glyph provider */
    const PharaohBitmapFont *font;
    PharaohBitmapTextDrawState *text;
    char *number_text; /* actual native 256-byte formatter buffer */
} PharaohPlacementCostContext;

/* Complete native0043E1A0. Clip/font/text storage must be the live shared state. */
void pharaoh_placement_cost_draw(const PharaohPlacementCostContext *context);
#endif
