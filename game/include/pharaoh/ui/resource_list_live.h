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
    uint8_t *players; /* 0x00EA1870, stride 0x49D8 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const int32_t *resource_count; /* 0x00F53E6C */
    const int32_t *resource_ids; /* 0x00F53E70: first resource (native 1-based index) */
    const int32_t *resource_image_base; /* 0x00F571FC */
    const PharaohResourceListPrice *prices; /* 0x005D2C48 */
    uint16_t *luxury_marker_top; /* 0x00603322 */
    uint16_t *luxury_marker_bottom; /* 0x00603326 */
    PharaohSquareButtonRecord *up; /* 0x005C5B90 */
    PharaohSquareButtonRecord *down; /* 0x005C5B78 */
    const PharaohEmpireCityRecord *cities; /* 0x0077DE00 */
    const PharaohEmpireTradeAmounts *limits; /* 0x0077646C */
    const PharaohLuxuryGoodsContext *luxury;
    const char *number_suffix; /* 0x0057C048 */
    /* Drawing/input adapters use the existing typed owner contexts. */
    void (*square_focus)(void *,int32_t,int32_t,const PharaohSquareButtonRecord *,int32_t,int32_t); /* 0x00425E80 */
    void (*square_input)(void *,int32_t,int32_t,PharaohSquareButtonRecord *,int32_t); /* 0x00425C40 */
    void (*square_draw)(void *,int32_t,int32_t,const PharaohSquareButtonRecord *,int32_t); /* 0x004256A0 */
    void (*number_centered)(void *,int32_t,char,const char *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CCE90 */
    void (*amount)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CCC30 */
    void (*finish)(void *); /* 0x0055A060: bind the earlier owner if available */
} PharaohResourceListLive;
/* 0x0055A0E0 */
void pharaoh_resource_list_draw_live(const PharaohResourceListLive *c);
#endif
