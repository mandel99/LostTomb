#pragma once
#include "building/TypeQueries.h"
typedef struct WallServiceLive {
    const int32_t *width; /* 0x00BCA2D0 */
    const int32_t *height; /* 0x00BCA2D4 */
    const int32_t *origin; /* 0x00BCA2D8 */
    const uint32_t *terrain; /* 0x00AF598C */
    const int16_t *buildingIds; /* 0x00B4E6FC */
    int16_t *wallValues; /* 0x00A9CC1C */
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    const BuildingModelRecord *models; /* 0x00705EA4 */
    int32_t *maximum; /* 0x009AB9E0 */
    int32_t *tile; /* 0x00BC9768 */
    int32_t *x; /* 0x00D3B4E4 */
    int32_t *y; /* 0x00D3B4E0 */
} WallServiceLive;
int32_t MapReduceWallAndBuildingValues(WallServiceLive *c,int32_t x,int32_t y); /*00482C10*/
typedef struct UndoTickLive {
    int32_t *active; /* 0x00BC9694 */
    int32_t *enabled; /* 0x00BC968C */
    int32_t *ticks; /* 0x00BC9688 */
    const int32_t *kind; /* 0x00BC9690 */
    const int32_t *count; /* 0x00BC95F0 */
    const uint8_t *earthquake; /* 0x0078A624 */
    uint8_t *redraw; /* 0x00E38DCA */
    BuildingTypeRecord *snapshot; /* 0x00BA7888 */
    int16_t *ids; /* 0x00BA746C */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
} UndoTickLive;
void MapUpdateUndoTimer(UndoTickLive *c); /*00485DC0*/
typedef struct BridgeSpanLive {
    const int32_t *origin; /* 0x00BCA2D8 */
    const uint32_t *terrain; /* 0x00AF598C */
    const uint8_t *marks; /* 0x00EE0C50 */
    const int32_t *neighborOffsets; /* 0x005F80FC, eight entries */
    int32_t *direction; /* 0x00BC96F4 */
    int32_t *length; /* 0x00BC96F8 */
    int32_t *end; /* 0x00BC96FC */
    int32_t *step; /* 0x00BC9700 */
    int32_t *start; /* 0x00BC9704 */
} BridgeSpanLive;
void MapFindShortWaterSpan(BridgeSpanLive *c,int32_t x,int32_t y); /*0047F200*/
