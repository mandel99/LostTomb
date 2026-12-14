#include "rendering/SunTempleDraw.h"

static int32_t WrappedAdd(int32_t a, int32_t b)
{
    return (int32_t)((uint32_t)a + (uint32_t)b);
}

/* Complete one-endpoint C translation of Pharaoh.exe 0x00542E10. */
void SunTempleDrawStageBlocks(
    const SunTempleDrawContext *context,
    int32_t buildingId, int32_t x, int32_t y)
{
    static const int32_t positions[4][2] = {
        {60, -29}, {187, -29}, {82, -96}, {170, -100}
    };
    int32_t count;

    switch (context->buildings[buildingId].monumentStage) {
    default: count = 0; break;
    case 1: case 10: case 11: count = 1; break;
    case 2: case 8: case 9: count = 2; break;
    case 3: case 6: case 7: count = 3; break;
    case 4: case 5: count = 4; break;
    }
    for (int32_t i = 0; i < count; ++i) {
        context->drawImage(context->userData,
            context->blockImageFirst + 13 + (i & 1),
            WrappedAdd(x, positions[i][0]),
            WrappedAdd(y, positions[i][1]));
    }
}
