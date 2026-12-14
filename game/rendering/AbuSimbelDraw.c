#include "rendering/AbuSimbelDraw.h"

typedef struct AbuSimbelPartOffset {
    int32_t view0X, view0Y, view3X, view3Y;
} AbuSimbelPartOffset;

static int32_t AddI32(int32_t a, int32_t b)
{ return (int32_t)((uint32_t)a + (uint32_t)b); }

/* Complete two-endpoint C translation of Pharaoh.exe 0x00401F70. */
void AbuSimbelDrawBuiltParts(
    const AbuSimbelDrawContext *c,
    int32_t buildingId, int32_t x, int32_t y)
{
    static const AbuSimbelPartOffset offsets[12] = {
        {243,-99,-411,-247},{401,-178,-253,-171},{540,-244,-114,-101},
        {243,-159,-411,-307},{401,-238,-253,-231},{540,-304,-114,-161},
        {228,-269,-396,-417},{386,-348,-238,-341},{525,-414,-99,-271},
        {208,-384,-376,-532},{366,-463,-218,-456},{505,-529,-79,-386}
    };
    int32_t mainId = buildingId - c->buildings[buildingId].subtype;
    const uint8_t *flags = c->buildings[mainId].abuSimbelBuiltParts;
    int32_t view = c->mapOrientation / 2;
    for (int32_t i = 0; i < 12; ++i) {
        int32_t image;
        if (flags[i] == 0) continue;
        image = (i / 3 < 2 ? c->partAImageFirst :
            c->partBImageFirst) + (view & 1);
        if (view == 0)
            c->drawImage(c->userData, image,
                AddI32(x, offsets[i].view0X),
                AddI32(y, offsets[i].view0Y));
        else if (view == 3)
            c->drawImage(c->userData, image,
                AddI32(x, offsets[i].view3X),
                AddI32(y, offsets[i].view3Y));
    }
}
