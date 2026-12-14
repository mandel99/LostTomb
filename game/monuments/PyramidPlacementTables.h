#pragma once
#include <stdint.h>
#include "monuments/MonumentPlacement.h"
#include "monuments/PlacementPreviewLive.h"
#include "monuments/PyramidPreview.h"

/* Word indexes into pyramidPlacementWords (exe 0x0056F890). */
enum {
    PyramidPlacementWords = 537,
    PyramidPlacementPartXy = 2 /* 0x0056F898, part 1.. */,
    PyramidPlacementMastabaXy = 288 /* 0x0056FD10 */,
    PyramidPlacementMastabaPartXy = 290 /* 0x0056FD18, part 1.. */,
    PyramidPlacementPieceOffsets = 360 /* 0x0056FE30 */,
    PyramidPlacementStripCounts = 513 /* 0x00570094 */,
    PyramidPlacementMastabaStripCounts = 518 /* 0x005700A8 */,
    PyramidPlacementStripOffsets = 521 /* 0x005700B4 */,
    PyramidPlacementMastabaStripOffsets = 526 /* 0x005700C8 */,
    PyramidPlacementEntryOffsets = 529 /* 0x005700D4 */,
    PyramidPlacementMastabaEntryOffsets = 534 /* 0x005700E8 */,
    PyramidPreviewPartRows = 3312,
    PyramidPreviewMastabaRow = 2880 /* 0x005F1D74 */
};

extern const int32_t pyramidPlacementWords[PyramidPlacementWords];
extern const PyramidPreviewPartLive pyramidPreviewParts[PyramidPreviewPartRows];
extern const int32_t pyramidSampleOffsets[4][36];
extern const PyramidCornerList pyramidCornerLists[5];
extern const PyramidCornerList mastabaCornerLists[3];

/* Points the static table members of a preview context at the exe copies. */
void PyramidPreviewBindTables(PyramidPreviewContext *p);
