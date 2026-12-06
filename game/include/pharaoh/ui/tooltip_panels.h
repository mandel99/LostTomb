#ifndef PHARAOH_UI_TOOLTIP_PANELS_H
#define PHARAOH_UI_TOOLTIP_PANELS_H
#include <stddef.h>
#include <stdint.h>

enum PharaohTooltipCommandKind { PHARAOH_TOOLTIP_BOX,PHARAOH_TOOLTIP_TEXT,
    PHARAOH_TOOLTIP_NUMBER,PHARAOH_TOOLTIP_RICH_TEXT };
typedef struct PharaohTooltipCommand { enum PharaohTooltipCommandKind kind;
    int32_t group,text,value,x,y,width,height; } PharaohTooltipCommand;
typedef struct PharaohTooltipWalker { int32_t type,next_id;uint8_t resource_id; } PharaohTooltipWalker;
typedef struct PharaohTooltipContext {
    int32_t mouse_x,mouse_y,ui_origin_x,ui_origin_y,screen_width,screen_height;
    int32_t box_x,box_y,box_width,box_height,line_count;
    int32_t type,text_id,window_id,redraw_request,tooltips_enabled;
    int32_t current_time,last_time,selected_walker,map_flag_type;
    int32_t overlay_type,senate_type,luxury_type,walker_goods_type;
    int32_t window_city,window_advisors,window_labor,window_donate;
    int32_t window_festival,window_hold_festival,window_building;
    int32_t window_empire,window_editor_empire,window_trade_prices;
    int32_t focus_button,arrow_focus,donate_exit,donate_action;
    int32_t priority_remove,priority_text_remove,priority_text_level;
    int32_t unemployment,culture,prosperity,monument,kingdom,tax;
    const char *composed_text;
    const PharaohTooltipWalker *walkers;size_t walker_count;
    const int32_t *luxury_kinds;size_t luxury_kind_count;
    int32_t (*measure_text)(void *,int32_t,int32_t);
    int32_t (*window_hover)(void *,int32_t,int32_t);
    int32_t (*empire_text)(void *,int32_t,uint8_t *);
    int32_t (*finish)(void *,int32_t,int32_t);
    void (*emit)(void *,const PharaohTooltipCommand *);
    void *user_data;
} PharaohTooltipContext;

int32_t pharaoh_tooltip_handle_hover(PharaohTooltipContext *);
void pharaoh_tooltip_draw_active(PharaohTooltipContext *);
void pharaoh_tooltip_draw_composed_text_box(PharaohTooltipContext *);
void pharaoh_tooltip_draw_senate(PharaohTooltipContext *);
void pharaoh_tooltip_draw_walker_goods(PharaohTooltipContext *);
void pharaoh_tooltip_draw_luxury_goods(PharaohTooltipContext *);
#endif
