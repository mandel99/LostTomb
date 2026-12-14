#pragma once
#include "ui/WindowDrawOperations.h"
#include "commerce/EmpireQueries.h"
#include "commerce/LuxuryGoods.h"
#include "scenario/PlayerRecord.h"

typedef struct ResourceListPrice {
    int32_t first, second;
} ResourceListPrice;
_Static_assert(sizeof(ResourceListPrice)==8,"price stride");
typedef struct ResourceListLive {
    const WindowGlobals *g;
    const WindowDrawOperations *draw;
    CityRecord *players; /* 0x00EA1870 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const int32_t *resourceCount; /* 0x00F53E6C */
    const int32_t *resourceIds; /* 0x00F53E70: first resource (native 1-based index) */
    const int32_t *resourceImageBase; /* 0x00F571FC */
    const ResourceListPrice *prices; /* 0x005D2C48 */
    uint16_t *luxuryMarkerTop; /* 0x00603322 */
    uint16_t *luxuryMarkerBottom; /* 0x00603326 */
    SquareButtonRecord *up; /* 0x005C5B90 */
    SquareButtonRecord *down; /* 0x005C5B78 */
    const EmpireCityRecord *cities; /* 0x0077DE00 */
    const EmpireTradeAmounts *limits; /* 0x0077646C */
    const LuxuryGoodsContext *luxury;
    const char *numberSuffix; /* 0x0057C048 */
    /* Drawing/input adapters use the existing typed owner contexts. */
    void (*squareFocus)(void *,int32_t,int32_t,const SquareButtonRecord *,int32_t,int32_t); /* 0x00425E80 */
    void (*squareInput)(void *,int32_t,int32_t,SquareButtonRecord *,int32_t); /* 0x00425C40 */
    void (*squareDraw)(void *,int32_t,int32_t,const SquareButtonRecord *,int32_t); /* 0x004256A0 */
    void (*numberCentered)(void *,int32_t,char,const char *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CCE90 */
    void (*amount)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CCC30 */
    void (*finish)(void *); /* 0x0055A060: bind the earlier owner if available */
} ResourceListLive;
/* 0x0055A0E0 */
void ResourceListDrawLive(const ResourceListLive *c);
