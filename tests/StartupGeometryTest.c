#include "monuments/StartupGeometry.h"
#include "monuments/MausoleumProjection.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdint.h>
#include <string.h>

typedef void (*PartGeometryInitializer)(ProjectionRecord *,
    const ProjectionSettings *);

typedef struct PartGeometryCase {
    PartGeometryInitializer initialize;
    int32_t count;
} PartGeometryCase;

static void ExpectedUpdate(ProjectionRecord *record,
    const ProjectionSettings *settings)
{
    const uint32_t x = record->mapX;
    const uint32_t y = record->mapY;
    const uint32_t sum = x + y;
    const uint32_t difference = x - y;
    const uint32_t step = settings->step + 1u;
    const uint32_t scaledSum = sum * settings->scale;
    const uint32_t steppedSum = sum * step;

    record->mapTileOffset = x + y * 228u;
    record->differenceStep = difference * step;
    record->sumStep = steppedSum;
    record->reverseDifferenceStep = (y - x) * step;
    record->reverseSumStep = 0u - steppedSum;
    record->sumScale = scaledSum;
    record->reverseDifferenceScale = (y - x) * settings->scale;
    record->reverseSumScale = 0u - scaledSum;
    record->differenceScale = difference * settings->scale;
}

static void VerifyInitializer(const PartGeometryCase *testCase,
    const ProjectionSettings *settings)
{
    ProjectionRecord actual[GrandTombPartCount];
    ProjectionRecord expected[GrandTombPartCount];
    int32_t index;

    memset(actual, 0xDE, sizeof(actual));
    memset(expected, 0xDE, sizeof(expected));
    for (index = 0; index < GrandTombPartCount; ++index) {
        actual[index].mapX = (uint32_t)(index * 3 - 7);
        actual[index].mapY = (uint32_t)(11 - index * 2);
        actual[index].preservedWord2 = UINT32_C(0x12345678);
        actual[index].preservedWord3 = UINT32_C(0x87654321);
        expected[index] = actual[index];
        if (index < testCase->count) {
            ExpectedUpdate(&expected[index], settings);
        }
    }

    testCase->initialize(actual, settings);
    assert(memcmp(actual, expected, sizeof(actual)) == 0);
}

static void VerifyMausoleumPartDescription(void)
{
    MausoleumPartDescriptor source[MausoleumPartCount] = {{0}};
    MausoleumPartDescriptor destination;
    MausoleumProjectionContext context = {source, NULL, 31u, 15u};

    source[0].dx = 2;
    source[0].dy = 1;
    source[0].size = 1;
    source[0].kind = 7;
    source[0].gridDelta = 19;
    source[0].viewX[0] = 23;
    source[0].viewY[0] = 29;

    MausoleumPartDescribe(&context, &destination, 0,
        MausoleumViewTop, MausoleumViewTop);
    assert(memcmp(&destination, &source[0], sizeof(destination)) == 0);

    MausoleumPartDescribe(&context, &destination, 0,
        MausoleumViewRight, MausoleumViewRight);
    assert(destination.dx == 1 && destination.dy == 2);
    assert(destination.gridDelta == 457);
    assert(destination.kind == source[0].kind);
    assert(destination.viewX[0] == source[0].viewX[0]);

    MausoleumPartDescribe(&context, &destination, 0,
        MausoleumViewBottom,
        MausoleumViewBottom);
    assert(destination.dx == 19 && destination.dy == 6);
    assert(destination.gridDelta == 1387);

    MausoleumPartDescribe(&context, &destination, 0,
        MausoleumViewLeft, MausoleumViewLeft);
    assert(destination.dx == 6 && destination.dy == 19);
    assert(destination.gridDelta == 4338);
}

static void VerifyMausoleumProjectionInitializer(void)
{
    MausoleumPartDescriptor initial[MausoleumPartCount] = {{0}};
    MausoleumPartDescriptor projected[
        MausoleumPartCount + 1] = {{0}};
    MausoleumProjectionContext context = {
        initial, projected, 30u, 15u
    };
    int32_t part;

    for (part = 0; part < MausoleumPartCount; ++part) {
        initial[part].dx = 2;
        initial[part].dy = 1;
        initial[part].size = 1;
        initial[part].kind = part;
        projected[part].dx = 4;
        projected[part].dy = 5;
        projected[part].size = 6;
        projected[part].kind = part + 7;
        projected[part].gridDelta = -1;
    }
    projected[MausoleumPartCount].gridDelta = 0x1234;

    MausoleumProjectionInitialize(&context);

    for (part = 0; part < MausoleumPartCount; ++part) {
        const MausoleumPartDescriptor *record = &projected[part];
        assert(record->dx == 4 && record->dy == 5 && record->size == 6);
        assert(record->kind == part + 7);
        assert(record->gridDelta == 230);
        assert(record->viewX[0] == 31 && record->viewY[0] == 45);
        assert(record->viewX[1] == 93 && record->viewY[1] == 15);
        assert(record->viewX[2] == -403 && record->viewY[2] == -375);
        assert(record->viewX[3] == -775 && record->viewY[3] == -195);
    }
    assert(projected[MausoleumPartCount].gridDelta == 0x1234);
}

int main(void)
{
    static const PartGeometryCase cases[] = {
        {AbuSimbelPartGeometryInitialize,
            AbuSimbelPartCount},
        {LibraryPartGeometryInitialize,
            LibraryPartCount},
        {CaesareumPartGeometryInitialize,
            CaesareumPartCount},
        {LighthousePartGeometryInitialize,
            LighthousePartCount},
        {SmallTombPartGeometryInitialize,
            SmallTombPartCount},
        {MediumTombPartGeometryInitialize,
            MediumTombPartCount},
        {LargeTombPartGeometryInitialize,
            LargeTombPartCount},
        {GrandTombPartGeometryInitialize,
            GrandTombPartCount},
        {SunTemplePartGeometryInitialize,
            SunTemplePartCount}
    };
    const ProjectionSettings settings = {30u, 15u};
    uint32_t index;

    for (index = 0; index < sizeof(cases) / sizeof(cases[0]); ++index) {
        VerifyInitializer(&cases[index], &settings);
    }
    VerifyMausoleumPartDescription();
    VerifyMausoleumProjectionInitializer();
    return 0;
}
