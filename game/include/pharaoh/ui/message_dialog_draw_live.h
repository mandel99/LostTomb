#ifndef PHARAOH_MESSAGE_DIALOG_DRAW_LIVE_H
#define PHARAOH_MESSAGE_DIALOG_DRAW_LIVE_H
#include <stdint.h>
#include <stddef.h>
#include "pharaoh/ui/message_actions.h"
#include "pharaoh/events/event_queries.h"
#include "pharaoh/commerce/empire_queries.h"

typedef struct PharaohDialogLayoutRecord {
    int16_t type, subtype, reserved_04, x, y, width, height;
    int16_t image, image_x, image_y, image2, image2_x, image2_y;
    int16_t title_x, title_y, subtitle_x, subtitle_y;
    uint8_t reserved_22[4];
    int16_t video_x, video_y;
    uint8_t reserved_2a[26];
    uint32_t title_offset, subtitle_offset, body_offset;
} PharaohDialogLayoutRecord;
_Static_assert(sizeof(PharaohDialogLayoutRecord)==0x50,"dialog stride");
_Static_assert(offsetof(PharaohDialogLayoutRecord,title_offset)==0x44,"title offset");
_Static_assert(offsetof(PharaohDialogLayoutRecord,video_x)==0x26,"video offset");

typedef struct PharaohMessageDialogDrawOperations {
    void *user;
    void (*format)(void *,int32_t,char *,int32_t); /* 00448330 */
    void (*city)(void *); /* 004DDDC0 */
    void (*sidebar)(void *); /* 0051E990 */
    void (*panel)(void *,int32_t,int32_t,int32_t,int32_t); /* 00536820 */
    void (*centered)(void *,const uint8_t *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 004CC720 */
    void (*raw)(void *,const uint8_t *,int32_t,int32_t,int32_t,uint16_t); /* 004CC770 */
    void (*image)(void *,int32_t,int32_t,int32_t); /* 0053E590 */
    void (*pattern)(void *,int32_t,int32_t,int32_t,int32_t); /* 00536990 */
    void (*wrapped)(void *,const uint8_t *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 004CD010 */
    void (*rich)(void *,const uint8_t *,int32_t,int32_t,int32_t,int32_t,int32_t); /* 004C8070 */
    void (*inner)(void *,int32_t,int32_t,int32_t,int32_t); /* 00536A30 */
    void (*fill)(void *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 004CD9D0 */
    void (*reset_links)(void *); /* 004C8040 */
    void (*text)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 004CCBB0 */
    void (*year)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 004CCCB0 */
    void (*amount)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 004CCC30 */
    const uint8_t *(*player_name)(void *); /* 00447840 */
    void (*number)(void *,int32_t,char,const char *,int32_t,int32_t,int32_t,uint16_t); /* 004CCE00 */
    void (*request_buttons)(void *); /* 004C5CE0 */
    void (*finish)(void *); /* 004C72B0 */
} PharaohMessageDialogDrawOperations;

typedef struct PharaohMessageDialogDrawLive {
    PharaohDialogLayoutRecord *layouts; /* E209B8 */
    const uint8_t *language_data; /* live E36C74 base */
    const PharaohMenuMessageRecord *messages; /* E95228 */
    const int32_t *selected_message; /* E951E4 */
    const int32_t *layout_id; /* D3B124 */
    const uint8_t *has_phrases; /* D3B184 */
    const int32_t *origin_x,*origin_y,*screen_width,*screen_height; /* E38DA8,DA4,DB0,DAC */
    const int32_t *font_a,*font_b,*font_title,*font_subtitle; /* F56FAC,F56F9C,F56FB4,F56F8C */
    int32_t *active_font_a,*active_font_b; /* D3B164,D3B168 */
    const int32_t *suppress_background; /* D3B140 */
    uint8_t *redraw; /* E38DCA */
    int32_t *x,*y,*padding,*body_x,*body_y,*subtitle_width; /* D3B160,15C,144,154,150,158 */
    const int32_t *special_image_mode; /* 978D7C */
    const int32_t *special_image,*special_image_alt,*image_base,*image_base_alt,*resource_base; /* F55C7C,F5690C,F55C04,F5731C,F571FC */
    const int16_t *last_image_height; /* D3B5BC */
    int32_t *text_height,*text_width; /* E20774,E20778 */
    int32_t *line_count,*visible_lines,*body_height,*body_width,*scroll; /* D3B138,13C,148,14C,134 */
    uint8_t *scroll_up_visible,*scroll_down_visible; /* 5C7E10,5C7E38 */
    const int32_t *show_video; /* D3B180 */
    int32_t *clip_left,*clip_right,*clip_top,*clip_bottom; /* D3B55C,558,554,550 */
    const int32_t *month,*year,*parameter,*resource; /* D3B174,178,170,16C */
    const int32_t *current_player; /* EAAC28 */
    const uint8_t *players; /* EA1870 stride 49D8 */
    const uint8_t *alternate_names; /* E39088 */
    const PharaohEmpireCityRecord *cities; /* 77DE00 */
    const int32_t *event_count; /* 785D70 */
    const PharaohScenarioEvent *events; /* 785D74 */
    const char *suffix_general,*suffix_quantity; /* 57C048,5E03EC */
    const PharaohMessageDialogDrawOperations *ops;
} PharaohMessageDialogDrawLive;
void pharaoh_message_dialog_draw_live(const PharaohMessageDialogDrawLive *c); /* 004C5E60 */
#endif
