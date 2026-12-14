#pragma once
#include "monuments/MausoleumProjection.h"

/* Pharaoh.exe 0x005E2AD8: the mausoleum part rows as the executable ships
   them. The projection initializer 0x004DEE10 later fills gridDelta and
   viewX/viewY in place; part descriptions 0x004DED50 read only offsets,
   size and kind. */
extern MausoleumPartDescriptor mausoleumParts[MausoleumPartCount];
