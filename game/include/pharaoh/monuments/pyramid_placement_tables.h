#ifndef PHARAOH_MONUMENTS_PYRAMID_PLACEMENT_TABLES_H
#define PHARAOH_MONUMENTS_PYRAMID_PLACEMENT_TABLES_H
#include <stdint.h>
#include "pharaoh/monuments/monument_placement.h"
#include "pharaoh/monuments/placement_preview_live.h"
#include "pharaoh/monuments/pyramid_preview.h"

/* Word indexes into pharaoh_pyramid_placement_words (exe 0x0056F890). */
enum {
    PHARAOH_PYRAMID_PLACEMENT_WORDS = 537,
    PHARAOH_PYRAMID_PLACEMENT_PART_XY = 2 /* 0x0056F898, part 1.. */,
    PHARAOH_PYRAMID_PLACEMENT_MASTABA_XY = 288 /* 0x0056FD10 */,
    PHARAOH_PYRAMID_PLACEMENT_MASTABA_PART_XY = 290 /* 0x0056FD18, part 1.. */,
    PHARAOH_PYRAMID_PLACEMENT_PIECE_OFFSETS = 360 /* 0x0056FE30 */,
    PHARAOH_PYRAMID_PLACEMENT_STRIP_COUNTS = 513 /* 0x00570094 */,
    PHARAOH_PYRAMID_PLACEMENT_MASTABA_STRIP_COUNTS = 518 /* 0x005700A8 */,
    PHARAOH_PYRAMID_PLACEMENT_STRIP_OFFSETS = 521 /* 0x005700B4 */,
    PHARAOH_PYRAMID_PLACEMENT_MASTABA_STRIP_OFFSETS = 526 /* 0x005700C8 */,
    PHARAOH_PYRAMID_PLACEMENT_ENTRY_OFFSETS = 529 /* 0x005700D4 */,
    PHARAOH_PYRAMID_PLACEMENT_MASTABA_ENTRY_OFFSETS = 534 /* 0x005700E8 */,
    PHARAOH_PYRAMID_PREVIEW_PART_ROWS = 3312,
    PHARAOH_PYRAMID_PREVIEW_MASTABA_ROW = 2880 /* 0x005F1D74 */
};

extern const int32_t pharaoh_pyramid_placement_words[PHARAOH_PYRAMID_PLACEMENT_WORDS];
extern const PharaohPyramidPreviewPartLive pharaoh_pyramid_preview_parts[PHARAOH_PYRAMID_PREVIEW_PART_ROWS];
extern const int32_t pharaoh_pyramid_sample_offsets[4][36];
extern const PharaohPyramidCornerList pharaoh_pyramid_corner_lists[5];
extern const PharaohPyramidCornerList pharaoh_mastaba_corner_lists[3];

/* Points the static table members of a preview context at the exe copies. */
void pharaoh_pyramid_preview_bind_tables(PharaohPyramidPreviewContext *p);
#endif
