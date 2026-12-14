#include "monuments/MausoleumProjection.h"

#include <string.h>
#include "building/BuildingRecord.h"

enum {
    MausoleumBoxWidth = 0x16,
    MausoleumBoxDepth = 8,
    MapGridWidth = 0xE4
};

static int32_t SignedWord(uint32_t value)
{
    int32_t result;
    memcpy(&result, &value, sizeof(result));
    return result;
}

static int32_t GridDelta(int32_t x, int32_t y)
{
    return SignedWord((uint32_t)x + (uint32_t)y * MapGridWidth);
}

static void ReflectPartInBox(MausoleumPartDescriptor *part)
{
    part->dx = SignedWord((uint32_t)MausoleumBoxWidth -
        (uint32_t)part->dx - (uint32_t)part->size);
    part->dy = SignedWord((uint32_t)MausoleumBoxDepth -
        (uint32_t)part->dy - (uint32_t)part->size);
}

/* Complete C translation of Pharaoh.exe 0x004E0C50. */
uint8_t MausoleumGetWorkTile(
    const BuildingRecord *records, int32_t index,
    int32_t *x, int32_t *y)
{
    *x = records[index].x;
    *y = records[index].y;
    return 1;
}

void MausoleumPartDescribe(
    const MausoleumProjectionContext *context,
    MausoleumPartDescriptor *destination, int32_t part,
    int32_t view, int32_t orientation)
{
    *destination = context->initialParts[part];

    if (orientation != MausoleumViewTop &&
        orientation != MausoleumViewBottom) {
        if (view == MausoleumViewBottom ||
            view == MausoleumViewLeft) {
            ReflectPartInBox(destination);
        }

        {
            const int32_t oldX = destination->dx;
            destination->dx = destination->dy;
            destination->dy = oldX;
        }
        destination->gridDelta = GridDelta(destination->dx,
            destination->dy);
        return;
    }

    if (view == MausoleumViewBottom ||
        view == MausoleumViewRight) {
        ReflectPartInBox(destination);
        destination->gridDelta = GridDelta(destination->dx,
            destination->dy);
    }
}

void MausoleumProjectionInitialize(
    MausoleumProjectionContext *context)
{
    int32_t part;
    const uint32_t horizontalStep = context->projectionScaleX + 1u;
    const uint32_t verticalScale = context->projectionScaleY;

    for (part = 0; part < MausoleumPartCount; ++part) {
        MausoleumPartDescriptor view;
        MausoleumPartDescriptor *destination =
            &context->projectedParts[part];
        uint32_t x;
        uint32_t y;

        MausoleumPartDescribe(context, &view, part,
            MausoleumViewTop, MausoleumViewTop);
        x = (uint32_t)view.dx;
        y = (uint32_t)view.dy;
        destination->gridDelta = SignedWord(x + y * MapGridWidth);
        destination->viewX[0] = SignedWord((x - y) * horizontalStep);
        destination->viewY[0] = SignedWord((x + y) * verticalScale);

        MausoleumPartDescribe(context, &view, part,
            MausoleumViewRight,
            MausoleumViewRight);
        x = (uint32_t)view.dx;
        y = (uint32_t)view.dy;
        destination->viewX[1] = SignedWord((x + y) * horizontalStep);
        destination->viewY[1] = SignedWord((y - x) * verticalScale);

        MausoleumPartDescribe(context, &view, part,
            MausoleumViewBottom,
            MausoleumViewBottom);
        x = (uint32_t)view.dx;
        y = (uint32_t)view.dy;
        destination->viewX[2] = SignedWord((y - x) * horizontalStep);
        destination->viewY[2] = SignedWord(
            0u - (x + y) * verticalScale);

        MausoleumPartDescribe(context, &view, part,
            MausoleumViewLeft,
            MausoleumViewLeft);
        x = (uint32_t)view.dx;
        y = (uint32_t)view.dy;
        destination->viewX[3] = SignedWord(
            0u - (x + y) * horizontalStep);
        destination->viewY[3] = SignedWord((x - y) * verticalScale);
    }
}
