#include "rendering/GranaryDraw.h"

enum { GranarySpots = 8, GranaryFoodSlots = 10 };

static int32_t AddI32(int32_t a, int32_t b)
{ return (int32_t)((uint32_t)a + (uint32_t)b); }

/* Complete C translation of Pharaoh.exe 0x00442280. The piles of each
   listed food are counted first (one more per 400 above 600, none above
   3200), then drawn on the eight spots. The native keeps advancing past the
   eighth spot into its own stack frame; the C stops there. */
void GranaryDrawStores(const GranaryDrawContext *c,
    int32_t buildingId, uint32_t tile, int32_t x, int32_t y)
{
    static const int32_t positions[GranarySpots][2] = {
        {110,-73},{126,-64},{145,-55},{161,-47},
        {94,-66},{111,-57},{130,-47},{147,-38}
    };
    int32_t piles[GranaryFoodSlots] = {0};
    const uint8_t edge = c->edgeFlags[tile];
    int32_t spot = 0, i;
    c->determineAvailableFoods(c->userData);
    if ((edge & 0x40) == 0) return;
    for (i = 0; i < *c->foodCount; ++i) {
        const int32_t resource = c->foodList[i];
        const int16_t stored =
            c->buildings[buildingId].granaryResourceStored[resource];
        int32_t limit, count = 0;
        if (stored == 0) continue;
        for (limit = 600; limit < 3800; limit += 400, ++count) {
            if (stored <= (limit > 3200 ? 3200 : limit)) {
                if (count < GranarySpots) piles[resource] = count + 1;
                break;
            }
        }
    }
    for (i = 0; i < *c->foodCount; ++i) {
        const int32_t resource = c->foodList[i];
        int32_t n;
        for (n = piles[resource]; n > 0 && spot < GranarySpots; --n, ++spot)
            c->drawImage(c->userData, *c->foodPileImage + resource - 1,
                AddI32(x, positions[spot][0]), AddI32(y, positions[spot][1]));
    }
}
