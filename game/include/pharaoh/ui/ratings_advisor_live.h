#ifndef PHARAOH_UI_RATINGS_ADVISOR_LIVE_H
#define PHARAOH_UI_RATINGS_ADVISOR_LIVE_H
#include "pharaoh/ui/window_draw_operations.h"
#include "pharaoh/ui/tab_strip_draw.h"
#include "pharaoh/assets/sprite_libraries.h"

/* The extra adapters bind the indicated clean owners with the host's layout,
 * font and scratch-text contexts. */
typedef struct PharaohRatingsAdvisorLive {
    const PharaohWindowGlobals *g;
    const PharaohWindowDrawOperations *o;
    const uint8_t *players; /* 0x00EA1870, stride 0x49D8 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const int32_t *portrait_image; /* 0x00F5681C */
    const int32_t *background_image; /* 0x00F55BC4 */
    const int32_t *goals; /* 0x00784C24, 4 rating targets */
    const uint8_t *goal_enabled; /* 0x00784C3C, 4 flags */
    const int32_t *population_enabled; /* 0x00784C58 */
    const int32_t *population_goal; /* 0x00784C5C */
    const int16_t *scenario_mode; /* 0x00784B60 */
    /* Housing goal: houses wanted, their level, and the house count for that
       level that 0x004F6AD0 stores when the advisors open. */
    const int32_t *house_goal; /* 0x00784C34 */
    const int32_t *house_level; /* 0x00784C38 */
    const int32_t *house_count; /* 0x00EADB28 */
    const char *suffix_general; /* 0x0057C048 */
    const char *suffix_centered; /* 0x005F76C0 */
    const char *suffix_goal; /* 0x007027D4 */
    const PharaohSpriteGroupRecord *sprite_groups; /* 0x004381A0 owner input */
    const PharaohTabStripContext *tabs;
    const PharaohSpriteColumnContext *columns;
    const int32_t *stored_amounts; /* 0x00784E7C */
    const int32_t *required_amounts; /* 0x00784DEC */
    void (*number_centered)(void *, int32_t value, char prefix, const char *suffix,
        int32_t x, int32_t y, int32_t width, int32_t font, uint16_t color); /* 0x004CCE90 */
    void (*multiline)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t width, int32_t font, uint16_t color, int32_t ox, int32_t oy); /* 0x004D6160 */
    void *user; /* first argument of number_centered and multiline */
} PharaohRatingsAdvisorLive;
void pharaoh_ratings_advisor_draw_live(const PharaohRatingsAdvisorLive *c); /* 004F6AF0 */
#endif
