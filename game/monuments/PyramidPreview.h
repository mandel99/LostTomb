#pragma once
#include "map/SurfaceTiles.h"
#include "map/TerrainQueries.h"

typedef struct PyramidPreviewContext {
    MapSurfaceContext *surface;
    const int32_t *tool; /* 0x005E6970 */
    const uint32_t *pieceCounts; /* 0x0056F7D8 */
    const uint32_t *styleFivePieceCounts; /* 0x0056F7EC */
    const int32_t *pieceOffsets; /* 0x0056FE30, 144 entries */
    const int32_t (*styleFivePieceXy)[2]; /* 0x0056FD10, 36 pairs */
    const int32_t *sampleOffsets; /* 0x005CFE10, four orientations x36 */
    const uint32_t *stripCounts; /* 0x00570094 */
    const uint32_t *styleFiveStripCounts; /* 0x005700A8 */
    const int32_t *stripOffsets; /* 0x005700B4 */
    const int32_t *styleFiveStripOffsets; /* 0x005700C8 */
    const int32_t *radiusByTool; /* 0x005F5D1C */
    uint32_t *selectedTile; /* 0x00BCA2C4 */
    uint32_t *anchorTile; /* 0x00BCA300 */
    int32_t *anchorX; /* 0x00BCA304 */
    int32_t *anchorY; /* 0x00BCA308 */
} PyramidPreviewContext;

/* Complete004ECEC0, logical AL result. Every known native consumer tests AL
   or NEG AL; incidental EAX high bits are not exposed as a C result.
   Surface fields alias actual style5E4EF4, orientationBCA2E0, count5CFCDC,
   map originBCA2D8, complex offsets5F5D08 and placementEAAE84. */
uint8_t PyramidPreviewIsAllowed(const PyramidPreviewContext *,
    uint32_t center,int32_t tool,uint32_t *failureFlags);
/* Complete callback004ED2D0 and parent004ED330. The ring bridge calls this
   actual C predicate, then publishes the chosen anchor; no placeholder. */
uint8_t PyramidPreviewTryTile(const PyramidPreviewContext *,
    uint32_t tile);
void PyramidPreviewFindPlace(const PyramidPreviewContext *);
