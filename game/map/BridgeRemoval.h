#pragma once

#include <stdint.h>

typedef struct BridgeRemovalContext {
    uint32_t *terrain; /* 0x00AF598C, DWORD grid. */
    uint8_t *pieces; /* 0x00ADC36C, BYTE grid. */
    uint8_t *propertyFlags; /* 0x00B285CC, BYTE grid. */
    const int16_t *actorIds; /* 0x00B350DC, WORD grid; nonzero test only. */
} BridgeRemovalContext;

/* Complete native0047F810: every nonzero mark previews, zero removes the
 * connected segment. Both routines follow the actual bordered grids until
 * a non-water or missing-piece cell; no replacement traversal cap. */
void MapBridgeMarkOrRemove(
    const BridgeRemovalContext *,uint32_t cell,uint32_t mark);
/* Complete native0047F9B0, full EAX count. Also clears property bit40 on
 * every visited piece, including when no actor occupies the segment. */
uint32_t MapBridgeCountOccupants(
    const BridgeRemovalContext *,uint32_t cell);
