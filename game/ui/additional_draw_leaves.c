#include "pharaoh/ui/additional_draw_leaves.h"
#include "pharaoh/scenario/player_record.h"
#include <stddef.h>

/* 0x00516020 */
void pharaoh_info_draw_primary_border(const PharaohAdditionalBorderBindings *c)
{
    const PharaohScenarioPlayerRuntime *p=
        (const PharaohScenarioPlayerRuntime *)(const void *)c->players+*c->current_player;
    if (p->festival_size!=0) return;
    const int16_t enabled=p->festival_square_placed;
    int32_t flags=(enabled!=0 && *c->flag==1);
    int32_t x=*c->x_a,y=*c->y_a;
    pharaoh_info_layout_draw_border(c->border,0,(int32_t)((uint32_t)x+82u),(int32_t)((uint32_t)y+153u),300,20,flags,x,y);
}

/* 0x005292B0 */
void pharaoh_info_draw_secondary_border(const PharaohAdditionalBorderBindings *c)
{
    if (*c->redraw_count<=5) return;
    const PharaohScenarioPlayerRuntime *p=
        (const PharaohScenarioPlayerRuntime *)(const void *)c->players+*c->current_player;
    if (p->festival_size!=0) return;
    const int16_t enabled=p->festival_square_placed;
    int32_t flags=(enabled!=0 && *c->flag==1);
    int32_t x=*c->x_b,y=*c->y_b;
    pharaoh_info_layout_draw_border(c->border,0,(int32_t)((uint32_t)x+102u),(int32_t)((uint32_t)y+348u),300,20,flags,*c->origin_x,*c->origin_y);
}

/* 0x0052F850 */
void pharaoh_ui_draw_raised_language_button(const PharaohRaisedButtonBindings *c)
{
    int32_t y=(int32_t)((uint32_t)*c->height-34u);
    *c->text_flag=0;
    pharaoh_graphics_draw_raised_rect(c->graphics,231,y,150,20);
    int32_t next_y=(int32_t)((uint32_t)*c->height-30u);
    pharaoh_ui_text_draw_centered_language(c->text,c->font,44,204,231,next_y,120,*c->font_id,0,*c->origin_x,*c->origin_y);
}
