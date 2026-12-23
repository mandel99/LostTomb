#pragma once

/* Footprint byte grid 0x00B285CC: bits 0..3 hold the building size; the
   construction preview marks tiles with 0x10 (shown as cleared land) and
   0x40, and clears both before each preview; 0x20 selects the alternate
   empty-ground group and 0x80 a paved road. */
enum FootprintFlag {
    FootprintSizeMask = 0x0fu,
    FootprintPreviewCleared = 0x10u,
    FootprintAlternateGround = 0x20u,
    FootprintPreviewMark = 0x40u,
    FootprintPavedRoad = 0x80u
};
