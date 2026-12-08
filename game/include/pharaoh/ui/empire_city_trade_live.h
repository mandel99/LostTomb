#ifndef PHARAOH_UI_EMPIRE_CITY_TRADE_LIVE_H
#define PHARAOH_UI_EMPIRE_CITY_TRADE_LIVE_H
#include <stdint.h>
#include "pharaoh/commerce/empire_queries.h"

/* Drawing adapters bind the indicated existing clean owners with the actual
 * font, layout, sprite and primitive contexts. All coordinates are native. */
typedef struct PharaohEmpireCityTradeOperations {
    void *user_data;
    void (*centered)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t width, int32_t font, uint16_t color, int32_t ox, int32_t oy); /* 004D6250 */
    void (*text)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t font, uint16_t color, int32_t ox, int32_t oy); /* 004D62F0 */
    void (*number)(void *, int32_t value, char prefix, const char *suffix,
        int32_t x, int32_t y, int32_t font, uint16_t color,
        int32_t ox, int32_t oy); /* 004D6860 */
    void (*amount)(void *, int32_t group, int32_t entry, int32_t value,
        int32_t x, int32_t y, int32_t font, uint16_t color); /* 004CCC30 */
    void (*inset)(void *, int32_t x, int32_t y, int32_t w, int32_t h); /* 004CD890 */
    void (*image)(void *, int32_t image, int32_t x, int32_t y); /* 0053E590 */
    void (*line)(void *, int32_t x1, int32_t y1, int32_t x2, int32_t y2,
        int32_t color); /* 004CD510 */
    void (*border)(void *, int32_t style, int32_t x, int32_t y, int32_t w,
        int32_t h, int32_t flags, int32_t ox, int32_t oy); /* 004D63D0 */
} PharaohEmpireCityTradeOperations;

typedef struct PharaohEmpireCityTradeLive {
    const int32_t *selected_object; /* 0x00784F14, 1-based */
    const int32_t *selected_city; /* 0x00784F18 */
    const int32_t *screen_width; /* 0x00E38DB0 */
    const int32_t *screen_height; /* 0x00E38DAC */
    const int32_t *origin_x; /* 0x00E38DA8 */
    const int32_t *origin_y; /* 0x00E38DA4 */
    const int32_t *font_black; /* 0x00F56F8C */
    const int32_t *font_small; /* 0x00F56F84 */
    const int32_t *resource_images; /* 0x00F571FC */
    const int32_t *arrow_images; /* 0x00F56974 */
    const int32_t *focus_secondary; /* 0x007056C4 */
    int32_t *text_width; /* 0x00E20778 */
    const PharaohEmpireObjectRecord *objects; /* 0x0077F748 */
    const PharaohEmpireCityRecord *cities; /* 0x0077DE00, stride 0x6A */
    const PharaohEmpireTradeAmounts *limits; /* 0x0077646C */
    const PharaohEmpireTradeAmounts *traded; /* 0x0077592C */
    const PharaohEmpireRouteRecord *routes; /* 0x00776FB0, kind at +0x140 */
    const uint8_t *players; /* 0x00EA1870, stride 0x49D8 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const char *number_suffix; /* 0x007027D4 */
    const PharaohEmpireCityTradeOperations *draw;
} PharaohEmpireCityTradeLive;

void pharaoh_empire_window_draw_city_trade_live(const PharaohEmpireCityTradeLive *c); /* 0052DB10 */
#endif
