#include "runtime/WindowGeometry.h"
#include <stdio.h>
#include <stdlib.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "line %d: %s\n", __LINE__, #x); exit(1); } } while (0)

int main(void)
{
    static const int32_t modes[] = {1, 2, 3, 99};
    static const int32_t widths[] = {640, 800, 1024, 640};
    static const int32_t heights[] = {480, 600, 768, 480};
    for (unsigned i = 0; i < sizeof(modes) / sizeof(modes[0]); ++i) {
        InitialWindowGeometryContext g;
        InitialWindowGeometry(modes[i], &g);
        CHECK(g.displayMode == modes[i]);
        CHECK(g.windowWidth == widths[i] && g.windowHeight == heights[i]);
        CHECK(g.viewportWidth == widths[i] && g.viewportHeight == heights[i]);
        CHECK(g.uiOriginX == (widths[i] - 640) / 2);
        CHECK(g.uiOriginY == (heights[i] - 480) / 2);
        CHECK(g.rgb565PitchBytes == widths[i] * 2);
        CHECK(g.framebufferBytes == (uint32_t)(widths[i] * heights[i] * 2));
        CHECK(g.hitWidth == widths[i] && g.hitHeight == heights[i]);
        CHECK(g.displayModeStatus == 1);
    }
    puts("native startup geometry: 4 display-mode cases passed");
    return 0;
}
