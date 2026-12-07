#include "pharaoh/rendering/granary_draw.h"

enum { GRANARY_SPOTS = 8, GRANARY_FOOD_SLOTS = 10 };

static int32_t add_i32(int32_t a, int32_t b)
{ return (int32_t)((uint32_t)a + (uint32_t)b); }

/* Complete C translation of Pharaoh.exe 0x00442280. The piles of each
   listed food are counted first (one more per 400 above 600, none above
   3200), then drawn on the eight spots. The native keeps advancing past the
   eighth spot into its own stack frame; the C stops there. */
void pharaoh_granary_draw_stores(const PharaohGranaryDrawContext *c,
    int32_t building_id, uint32_t tile, int32_t x, int32_t y)
{
    static const int32_t positions[GRANARY_SPOTS][2] = {
        {110,-73},{126,-64},{145,-55},{161,-47},
        {94,-66},{111,-57},{130,-47},{147,-38}
    };
    int32_t piles[GRANARY_FOOD_SLOTS] = {0};
    const uint8_t edge = c->edge_flags[tile];
    int32_t spot = 0, i;
    c->determine_available_foods(c->user_data);
    if ((edge & 0x40) == 0) return;
    for (i = 0; i < *c->food_count; ++i) {
        const int32_t resource = c->food_list[i];
        const int16_t stored =
            c->buildings[building_id].granary_resource_stored[resource];
        int32_t limit, count = 0;
        if (stored == 0) continue;
        for (limit = 600; limit < 3800; limit += 400, ++count) {
            if (stored <= (limit > 3200 ? 3200 : limit)) {
                if (count < GRANARY_SPOTS) piles[resource] = count + 1;
                break;
            }
        }
    }
    for (i = 0; i < *c->food_count; ++i) {
        const int32_t resource = c->food_list[i];
        int32_t n;
        for (n = piles[resource]; n > 0 && spot < GRANARY_SPOTS; --n, ++spot)
            c->draw_image(c->user_data, *c->food_pile_image + resource - 1,
                add_i32(x, positions[spot][0]), add_i32(y, positions[spot][1]));
    }
}
