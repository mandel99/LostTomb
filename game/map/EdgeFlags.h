#pragma once

/* Edge byte grid 0x00B67D1C: bits 0..2 hold the tile's x offset in
   its building, bits 3..5 its y offset, and 0x40 marks the tile the building
   draws from. */
enum EdgeFlag {
    EdgeOffsetX2 = 0x02u,
    EdgeOffsetY2 = 0x10u,
    EdgeDrawTile = 0x40u
};
