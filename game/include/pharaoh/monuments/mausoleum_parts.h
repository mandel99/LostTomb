#ifndef PHARAOH_MONUMENTS_MAUSOLEUM_PARTS_H
#define PHARAOH_MONUMENTS_MAUSOLEUM_PARTS_H
#include "pharaoh/monuments/mausoleum_projection.h"

/* Pharaoh.exe 0x005E2AD8: the mausoleum part rows as the executable ships
   them. The projection initializer 0x004DEE10 later fills grid_delta and
   view_x/view_y in place; part descriptions 0x004DED50 read only offsets,
   size and kind. */
extern const PharaohMausoleumPartDescriptor pharaoh_mausoleum_parts[PHARAOH_MAUSOLEUM_PART_COUNT];

#endif
