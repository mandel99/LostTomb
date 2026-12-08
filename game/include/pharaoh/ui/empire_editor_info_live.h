#ifndef PHARAOH_EMPIRE_EDITOR_INFO_LIVE_H
#define PHARAOH_EMPIRE_EDITOR_INFO_LIVE_H
#include "pharaoh/ui/window_draw_operations.h"
#include "pharaoh/commerce/empire_queries.h"
#include "pharaoh/assets/sprite_libraries.h"

typedef struct PharaohEmpireEditorInfoLive {
    PharaohWindowGlobals g;
    const PharaohWindowDrawOperations *draw;
    const int32_t *mode, *object_mode, *selected_image, *selected_object; /* 0x00775928, 0x00775920, 0x00775924, 0x0077591C */
    const int32_t *selected_route; /* 0x005D2A30 */
    const int32_t *image_count; /* 126517C */
    PharaohSpriteImageRecord *images; /* 10D69F8 */
    const PharaohEmpireObjectRecord *objects; /* 0x0077F748 */
    const PharaohEmpireRouteRecord *routes; /* 0x00776FB0 */
    const uint8_t *alternate_names; /* 0x00E39088 */
    const int32_t *resource_image_base; /* 0x00F571FC */
    int32_t *clip_left, *clip_right, *clip_top, *clip_bottom; /* 0x00D3B55C, 0x00D3B554, 0x00D3B558, 0x00D3B550 */
    const int32_t *small_font; /* 0x00F56F84 */
    const char *number_suffix, *route_suffix; /* 0x0057C048, 0x007027D4 */
    void *user;
    void (*raised)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x004CD930 */
    void (*inset)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x004CD890 */
    void (*centered_number)(void *,int32_t,char,const char *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CCE90 */
    void (*multiline)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D6160 */
    uint8_t (*next_frame)(void *,int32_t,uint8_t); /* 0x0052F790 */
    void (*hint)(void *); /* 0x0052F850, previously translated */
} PharaohEmpireEditorInfoLive;
void pharaoh_empire_editor_info_draw_live(const PharaohEmpireEditorInfoLive *); /* 0052EC50 */
#endif
