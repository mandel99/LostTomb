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
    PharaohDialogLayoutRecord *layouts; /* 0x00E209B8 */
    const uint8_t *language_data; /* pointer stored at 0x00E36C74 */
    const PharaohMenuMessageRecord *messages; /* 0x00E95228 */
    const int32_t *selected_message; /* 0x00E951E4 */
    const int32_t *layout_id; /* 0x00D3B124 */
    const uint8_t *has_phrases; /* 0x00D3B184 */
    const int32_t *origin_x,*origin_y,*screen_width,*screen_height; /* 0x00E38DA8 0x00E38DA4 0x00E38DB0 0x00E38DAC */
    const int32_t *font_a,*font_b,*font_title,*font_subtitle; /* 0x00F56FAC 0x00F56F9C 0x00F56FB4 0x00F56F8C */
    int32_t *active_font_a,*active_font_b; /* 0x00D3B164 0x00D3B168 */
    const int32_t *suppress_background; /* 0x00D3B140 */
    uint8_t *redraw; /* 0x00E38DCA */
    int32_t *x,*y,*padding,*body_x,*body_y,*subtitle_width; /* 0x00D3B160 0x00D3B15C 0x00D3B144 0x00D3B154 0x00D3B150 0x00D3B158 */
    const int32_t *special_image_mode; /* 0x00978D7C */
    const int32_t *special_image,*special_image_alt,*image_base,*image_base_alt,*resource_base; /* 0x00F55C7C 0x00F5690C 0x00F55C04 0x00F5731C 0x00F571FC */
    const int16_t *last_image_height; /* 0x00D3B5BC */
    int32_t *text_height,*text_width; /* 0x00E20774 0x00E20778 */
    int32_t *line_count,*visible_lines,*body_height,*body_width,*scroll; /* 0x00D3B138 0x00D3B13C 0x00D3B148 0x00D3B14C 0x00D3B134 */
    uint8_t *scroll_up_visible,*scroll_down_visible; /* 0x005C7E10 0x005C7E38 */
    const int32_t *show_video; /* 0x00D3B180 */
    int32_t *clip_left,*clip_right,*clip_top,*clip_bottom; /* 0x00D3B55C 0x00D3B558 0x00D3B554 0x00D3B550 */
    const int32_t *month,*year,*parameter,*resource; /* 0x00D3B174 0x00D3B178 0x00D3B170 0x00D3B16C */
    const int32_t *current_player; /* 0x00EAAC28 */
    const uint8_t *players; /* 0x00EA1870, stride 49D8 */
    const uint8_t *alternate_names; /* 0x00E39088 */
    const PharaohEmpireCityRecord *cities; /* 0x0077DE00 */
    const int32_t *event_count; /* 0x00785D70 */
    const PharaohScenarioEvent *events; /* 0x00785D74 */
    const char *suffix_general,*suffix_quantity; /* 0x0057C048 0x005E03EC */
    const PharaohMessageDialogDrawOperations *ops;
} PharaohMessageDialogDrawLive;
void pharaoh_message_dialog_draw_live(const PharaohMessageDialogDrawLive *c); /* 004C5E60 */
#endif
