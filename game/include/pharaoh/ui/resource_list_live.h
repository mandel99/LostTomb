#ifndef PHARAOH_RESOURCE_LIST_LIVE_H
#define PHARAOH_RESOURCE_LIST_LIVE_H
#include "pharaoh/ui/window_draw_operations.h"
#include "pharaoh/commerce/empire_queries.h"
#include "pharaoh/commerce/luxury_goods.h"

typedef struct PharaohResourceListPrice {
    int32_t first, second;
} PharaohResourceListPrice;
_Static_assert(sizeof(PharaohResourceListPrice)==8,"price stride");
typedef struct PharaohResourceListLive {
    const PharaohWindowGlobals *g;
    const PharaohWindowDrawOperations *draw;
    uint8_t *players; /* 00EA1870, stride 0x49D8 */
    const int32_t *current_player; /* 00EAAC28 */
    const int32_t *resource_count; /* 00F53E6C */
    const int32_t *resource_ids; /* 00F53E70: first resource (native 1-based index) */
    const int32_t *resource_image_base; /* 00F571FC */
    const PharaohResourceListPrice *prices; /* 005D2C48 */
    uint16_t *luxury_marker_top, *luxury_marker_bottom; /* 00603322, 00603326 */
    PharaohSquareButtonRecord *up, *down; /* 005C5B90, 005C5B78 */
    const PharaohEmpireCityRecord *cities;
    const PharaohEmpireTradeAmounts *limits;
    const PharaohLuxuryGoodsContext *luxury;
    const char *number_suffix; /* 0057C048 */
    /* Drawing/input adapters use the existing typed owner contexts. */
    void (*square_focus)(void *,int32_t,int32_t,const PharaohSquareButtonRecord *,int32_t,int32_t); /* 00425E80 */
    void (*square_input)(void *,int32_t,int32_t,PharaohSquareButtonRecord *,int32_t); /* 00425C40 */
    void (*square_draw)(void *,int32_t,int32_t,const PharaohSquareButtonRecord *,int32_t); /* 004256A0 */
    void (*number_centered)(void *,int32_t,char,const char *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 004CCE90 */
    void (*amount)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 004CCC30 */
    void (*finish)(void *); /* 0055A060: bind the earlier owner if available */
} PharaohResourceListLive;
/* 0x0055A0E0 */
void pharaoh_resource_list_draw_live(const PharaohResourceListLive *c);
#endif
