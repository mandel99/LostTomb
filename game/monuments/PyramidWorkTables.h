#pragma once
#include <stdint.h>

/* Word indexes into pyramidWorkWords (exe 0x005F5898). */
enum {
    PyramidWorkWords = 1237,
    PyramidWorkSegments = 260 /* 0x005F5CA8 */,
    PyramidWorkComplexTemples = 284 /* 0x005F5D08 */,
    PyramidWorkMastabaPairs = 304 /* 0x005F5D58 */,
    PyramidWorkPyramidPairs = 424 /* 0x005F5F38 */,
    PyramidWorkStageDistanceMode = 1204 /* 0x005F6B68 */,
    PyramidWorkFarPartOffsets = 1215 /* 0x005F6B94 */,
    PyramidWorkCornerDx = 1225 /* 0x005F6BBC */,
    PyramidWorkCornerDy = 1229 /* 0x005F6BCC */,
    PyramidWorkCornerOffsets = 1233 /* 0x005F6BDC */
};
extern const int32_t pyramidWorkWords[PyramidWorkWords]; /* 0x005F5898 */
