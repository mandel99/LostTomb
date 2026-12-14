#pragma once

#include <stddef.h>
#include <stdint.h>

#include "building/TypeQueries.h"
#include "map/WaterBuildingImages.h"
#include "rendering/WaterLiftImage.h"
#include "simulation/FloodBuild.h"
#include "simulation/FloodSettings.h"
#include "ui/CityMessagePublish.h"

/* Player record fields read by 0x004BD590 (0x00EA1870 + player * 0x49D8). */
typedef struct FloodPlayer {
    uint8_t reserved0000[0x24];
    int32_t native24;                        /* read by 0x00467220 */
    uint8_t reserved0028[0x4450];
    int16_t osirisComplexCount;
    uint8_t reserved447a[0x2b2];
    int32_t osirisComplexBuilding;
    uint8_t reserved4730[0x2a8];
} FloodPlayer;
_Static_assert(sizeof(FloodPlayer) == 0x49d8 &&
    offsetof(FloodPlayer, native24) == 0x24 &&
    offsetof(FloodPlayer, osirisComplexCount) == 0x4478 &&
    offsetof(FloodPlayer, osirisComplexBuilding) == 0x472c,
    "native flood player fields");

typedef struct FloodCanalContext {
    FloodWorld *world;                 /* Floods object, 0x00D05720 */
    BuildingTypeRecord *buildings;
    uint32_t *terrain;                        /* 0x00AF598C */
    uint32_t *tileImages;                    /* 0x00B7482C */
    const int16_t *buildingIds;              /* 0x00B4E6FC */
    const uint8_t *footprintFlags;           /* 0x00B285CC, bit 0x80 */
    uint8_t *visited;                         /* 0x00AE8E7C */
    const int32_t *canalImageBase;          /* 0x00F56B84 */
    int32_t *queue;                           /* 0x0078C414, 1000 DWORDs */
    int32_t *queueHead, *queueTail;         /* 0x0078C410/0x0078C40C */
    int32_t *markCursor;                     /* 0x00BC9768 */
    const int32_t *neighborOffsets;          /* 0x005CD678, 4 DWORDs */
    MapSurfaceContext *surface;        /* 0x00487EC0 */
    BuildingFootprintMap *footprintMap;
    WaterLiftImageState *waterLift;
    const CityMessagePublishContext *messages;
    uint32_t *event54Popup;                  /* 0x00E950DC */
    const int16_t *godsEnabled;              /* 0x007848E2 */
    const FloodPlayer *players;        /* 0x00EA1870 */
    const uint32_t *currentPlayer;           /* 0x00EAAC28 */
} FloodCanalContext;

/* Complete typed C translations of Pharaoh.exe entries. */
void CanalFloodFill(FloodCanalContext *c, int32_t tile);            /* 0x00468590 */
void FillCanalAt(FloodCanalContext *c, const FloodTile *t);  /* 0x004BECC0 */
void FloodsFillCanals(FloodCanalContext *c);                        /* 0x004BEB90 */
void FloodManagerFloodPredictionNotification(FloodCanalContext *c);            /* 0x004BE640 */
