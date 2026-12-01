#ifndef PHARAOH_EMPIRE_EDITOR_INFO_LIVE_H
#define PHARAOH_EMPIRE_EDITOR_INFO_LIVE_H
#include "pharaoh/ui/window_draw_operations.h"
#include "pharaoh/commerce/empire_queries.h"
#include "pharaoh/assets/sprite_libraries.h"

typedef struct PharaohEmpireEditorInfoLive {
    PharaohWindowGlobals g;
    const PharaohWindowDrawOperations *draw;
    const int32_t *mode, *object_mode, *selected_image, *selected_object; /* 775928,775920,775924,77591C */
    const int32_t *selected_route; /* 5D2A30 */
    const int32_t *image_count; /* 126517C */
    PharaohSpriteImageRecord *images; /* 10D69F8 */
    const PharaohEmpireObjectRecord *objects; /* 77F748 */
    const PharaohEmpireRouteRecord *routes; /* 776FB0 */
    const uint8_t *alternate_names; /* E39088 */
    const int32_t *resource_image_base; /* F571FC */
    int32_t *clip_left, *clip_right, *clip_top, *clip_bottom; /* D3B55C,D3B554,D3B558,D3B550 */
    const int32_t *small_font; /* F56F84 */
    const char *number_suffix, *route_suffix; /* 57C048,7027D4 */
    void *user;
    void (*raised)(void *,int32_t,int32_t,int32_t,int32_t); /* 4CD930 */
    void (*inset)(void *,int32_t,int32_t,int32_t,int32_t); /* 4CD890 */
    void (*centered_number)(void *,int32_t,char,const char *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 4CCE90 */
    void (*multiline)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 4D6160 */
    uint8_t (*next_frame)(void *,int32_t,uint8_t); /* 52F790 */
    void (*hint)(void *); /* 52F850, previously translated */
} PharaohEmpireEditorInfoLive;
void pharaoh_empire_editor_info_draw_live(const PharaohEmpireEditorInfoLive *); /* 0052EC50 */
#endif
