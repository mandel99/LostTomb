#ifndef PHARAOH_MESSAGE_WINDOW_LIVE_H
#define PHARAOH_MESSAGE_WINDOW_LIVE_H
#include "pharaoh/ui/window_draw_operations.h"
typedef struct PharaohMessageDefinitionLive { int16_t category,subtype; uint8_t reserved04[6]; int16_t width,height; uint8_t reserved0e[46]; uint32_t media; uint8_t reserved40[4]; uint32_t subtitle; uint8_t reserved48[4]; uint32_t body; } PharaohMessageDefinitionLive;
typedef struct PharaohMessageEventLive { int16_t body,subtitle,extra; uint8_t reserved06[2]; int16_t amount,resource,duration; uint8_t reserved0e[34]; } PharaohMessageEventLive;
typedef struct PharaohMessageRequestLive { uint8_t reserved00[48]; int16_t status; uint8_t reserved32[74]; } PharaohMessageRequestLive;
typedef struct PharaohMessageWindowLive {
    const PharaohWindowDrawOperations *draw;
    const PharaohMessageDefinitionLive *definitions; /* 0x00E209B8 */
    const uint8_t *const volatile *blob; /* 0x00E36C74 */
    const PharaohMessageEventLive *events; /* 0x00E95238 */
    const PharaohMessageRequestLive *requests; /* 0x00785D74; native request ID must be valid */
    const volatile int32_t *request_count; /* 0x00785D70 */
    const volatile int32_t *id,*event_index,*origin_x,*origin_y,*normal_font,*heading_font,*highlight_font,*image_base,*resource_base; /* 0x00D3B124 0x00E951E4 0x00E38DA8 0x00E38DA4 0x00F56F8C 0x00F56F9C 0x00F56FA4 0x00F55C34 0x00F571FC */
    const volatile uint8_t *event_mode,*redraw,*state; /* 0x00D3B184 0x00E38DCA 0x00E38DDA */
    volatile int32_t *x,*y,*heading,*highlight,*background_mode,*city_id,*year,*argument,*text_width,*text_height,*scroll_y,*scroll_offset,*lines,*lines_minus_one,*line_width; /* 0x00D3B160 0x00D3B15C 0x00D3B168 0x00D3B164 0x00D3B140 0x00D3B174 0x00D3B178 0x00D3B170 0x00E20778 0x00E20774 0x00D3B144 0x00D3B150 0x00D3B148 0x00D3B13C 0x00D3B14C */
    const char *suffix; /* 0x0057C048 */
    void *user;
    void (*format)(void *,int32_t,char *,int32_t); /* 448330 */
    void (*city)(void *); /* 4DDDC0 */
    void (*sidebar)(void *); /* 51E990 */
    void (*reset_links)(void *); /* 4C8040 */
    void (*video)(void *,const char *,int32_t,int32_t,int32_t,int32_t); /* 538DC0 */
    uint8_t (*dimensions)(void *,int32_t,int32_t *,int32_t *); /* 53E530 */
    void (*inner)(void *,int32_t,int32_t,int32_t,int32_t); /* 536A30 */
    void (*centered_string)(void *,const uint8_t *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 4CC720 */
    void (*selection)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 4CCBB0 */
    void (*draw_year)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 4CCCB0 */
    void (*amount)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 4CCC30 */
    void (*number)(void *,int32_t,char,const char *,int32_t,int32_t,int32_t,uint16_t); /* 4CCE00 */
    const char *(*player_name)(void *); /* 447840 */
    void (*rich)(void *,const uint8_t *,int32_t,int32_t,int32_t,int32_t,int32_t); /* 4C8070 */
    void (*finish)(void *); /* 4C7340 */
} PharaohMessageWindowLive;
void pharaoh_message_window_draw_live(const PharaohMessageWindowLive *); /* 004C6C70 */
#endif
