#include "pharaoh/ui/tooltip_hover_live.h"
#include "pharaoh/rendering/overlay_ids.h"
#include "pharaoh/walker/walker_type_ids.h"
#include "pharaoh/ui/window_ids.h"
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/building/building_type_ids.h"
#include <stddef.h>

const int32_t pharaoh_tooltip_building_button_text[55]={
    [40]=71,71,72,72,73,74,70,76,77,78,79,80,81,82,83,
};

_Static_assert(sizeof(PharaohWalkerQueryRecord)==0x184, "walker stride");
_Static_assert(offsetof(PharaohWalkerQueryRecord,type)==0xa, "walker type");
_Static_assert(offsetof(PharaohWalkerQueryRecord,next_walker_id_on_same_tile)==8, "walker link");
_Static_assert(sizeof(PharaohBuildingTypeRecord)==0x108, "building stride");
_Static_assert(offsetof(PharaohBuildingTypeRecord,building_type)==0x10, "building type");

/* Native ADD/SUB wrap, including the signed elapsed-time comparison. */
static int32_t add32(int32_t a, int32_t b) { return (int32_t)((uint32_t)a+(uint32_t)b); }
static int32_t sub32(int32_t a, int32_t b) { return (int32_t)((uint32_t)a-(uint32_t)b); }
static int between(int32_t v,int32_t lo,int32_t hi) { return v>=lo && v<=hi; }

/* 0x004C8750 */
int32_t pharaoh_tooltip_handle_hover_live(PharaohTooltipHoverLive *c) {
    int32_t now, elapsed, image, focus, v;
    uint8_t window;
    if (*c->redraw) return 0;
    if (*c->mode==0) goto reset_fresh;
    now=*c->clock_ms;
    elapsed=sub32(now,*c->last_ms);
    window=*c->window;
    switch(window) {
    case 1:
        if (*c->flood_suppressed==1) {
            int32_t walker=c->walker_grid[*c->hover_tile];
            if (*c->flood_focus_available>0 && between(*c->focus,1,8))
                *c->text_id=add32(*c->focus,0xa6);
            image=*c->image_focus;
            if (image==14) *c->text_id=0xb1;
            else {
                if (between(image,1,16)) *c->text_id=add32(image,0x90);
                if (image==20) *c->text_id=0xaf;
                else if (image==21) *c->text_id=0xb0;
            }
            while (walker!=0 && c->walkers[walker].type!=WalkerTypeMapFlag)
                walker=c->walkers[walker].next_walker_id_on_same_tile;
            if (walker==0) goto reset;
            *c->panel_aux=*c->anchor_aux;
            *c->text_id=1; *c->panel_kind=4; *c->panel_window=1;
            *c->panel_x=*c->anchor_x; *c->panel_y=*c->anchor_y;
            *c->redraw=2;
            return 1;
        }
        v=*c->city_panel_mode;
        if (v!=0 && v!=1) return 0;
        image=*c->image_focus;
        if (image==20) {
            *c->text_id=*c->submenu_focus ? add32(*c->submenu_focus,0x2b) : (v==0?20:12);
            break;
        }
        if (between(image,10,29)) { *c->text_id=v==0?image:12; break; }
        if (between(image,30,49)) {
            if (v!=0 || image!=45 || *c->suppress_image_45==0) *c->text_id=sub32(image,10);
            break;
        }
        if (v==0 && between(image,50,69)) { *c->text_id=sub32(image,9); break; }
        if (v==0 && *c->focus_a0) { *c->text_id=0x24; break; }
        if (*c->focus_a8) { *c->text_id=add32(*c->focus_a8,0x32); break; }
        if (*c->focus_9c) { *c->text_id=add32(*c->focus_9c,0x3c); break; }
        {
            int32_t tile=*c->hover_tile, id;
            int16_t type;
            if (!tile || (*c->overlay!=OverlayNone && *c->overlay!=OverlayHideCliffs)) goto reset;
            id=c->building_grid[tile];
            if (c->terrain_grid[tile]&0x40u) goto reset;
            /* Native reads the type before testing the ID. */
            type=c->buildings[id].building_type;
            if (type==BuildingFestivalSquare || id<=0 || (type!=BuildingTownPalace && type!=BuildingVillagePalaceUp && type!=BuildingTownPalaceUp && type!=BuildingCityPalace)) goto reset;
            *c->panel_aux=*c->anchor_aux;
            *c->panel_kind=2; *c->redraw=2; *c->text_id=1; *c->panel_window=1;
            *c->panel_x=*c->anchor_x; *c->panel_y=*c->anchor_y;
            return 1;
        }
    case 7:
        image=*c->image_focus;
        if (between(image,10,24)) { *c->text_id=add32(image,0x3d); break; }
        if (between(image,25,29)) { *c->text_id=sub32(image,0x18); break; }
        focus=*c->focus;
        switch(*c->advisor) {
        case 1:
            if (focus) *c->text_id=0x5c;
            else if (*c->arrow_focus) *c->text_id=0x5d;
            else goto reset;
            break;
        case 4:
            if (focus==2) {
                const PharaohScenarioPlayerRuntime *p=(const PharaohScenarioPlayerRuntime *)(const void *)c->player_records+*c->current_player;
                if (!p->salary_enabled) return 0;
            } else if (focus==0) goto reset;
            else if (focus>2) {
                if (focus!=3) goto reset;
                *c->text_id=0x85; break;
            }
            *c->text_id=add32(focus,0x5f); break;
        case 5: if (!between(focus,1,4)) goto reset; *c->text_id=add32(focus,0x67); break;
        case 2: if (focus!=19) goto reset; *c->text_id=0x90; break;
        case 3: if (focus!=19) goto reset; *c->text_id=0x8f; break;
        case 6:
            if (focus==3) {
                *c->panel_kind=3; *c->panel_x=*c->anchor_x; *c->redraw=2;
                *c->text_id=1; *c->panel_window=7; *c->panel_aux=*c->anchor_aux; *c->panel_y=*c->anchor_y;
                return 1;
            }
            if (focus==1) *c->text_id=0x6c;
            else if (focus==2) *c->text_id=0x2a;
            else if (focus==0) goto reset;
            else *c->text_id=0x6d;
            break;
        case 7: if (!focus) goto reset; *c->text_id=0x71; break;
        case 11: if (!focus) goto reset; *c->text_id=0x72; break;
        case 12: if (!*c->arrow_focus) goto reset; *c->text_id=0x7a; break;
        default: goto reset;
        }
        break;
    case 0x2a:
        focus=*c->focus; if (!focus) goto reset;
        *c->text_id=focus==1?0x5e:0x5f; break;
    case 0x2d:
        focus=*c->focus;
        if (focus==1) *c->text_id=100;
        else if (focus==2) *c->text_id=0x65;
        else if (focus) *c->text_id=0x66;
        else if (*c->arrow_focus) *c->text_id=0x67;
        else goto reset;
        break;
    case 0x2b: case 0x52:
        image=*c->image_focus;
        if (image==10) *c->text_id=1;
        else if (image==11) *c->text_id=2;
        else if (image==12) *c->text_id=0x73;
        else if (image==13) *c->text_id=0x74;
        else {
            focus=*c->focus;
            if (!between(focus,1,5)) goto reset;
            /* A zero count leaves the previous tooltip ID untouched. */
            if (c->festival_counts[focus-1]) *c->text_id=add32(focus,0x74);
        }
        break;
    case 9:
        v=*c->building_info_kind; image=*c->image_focus;
        if (between(image,10,29)) { *c->text_id=sub32(image,9); break; }
        if (v==4 || v==5 || v==6) break; /* Retain old text. */
        if (between(image,40,54)) { *c->text_id=c->building_button_text[image]; break; }
        if (v!=2 || !between(c->buildings[*c->building_info_id].building_type,10,29) || !*c->focus) goto reset;
        *c->text_id=0x7b; break;
    case 0x0d: case 0x10: return 0;
    case 0x14: case 0x15: {
        uint8_t flag=0; /* output-only in the existing trade tooltip owners */
        v=window==WindowWorldMap?c->empire_resource(c->user,&flag):c->editor_resource(c->user,&flag);
        if (v) v=add32(v,0x85);
        else {
            image=*c->image_focus;
            if (image==12) v=0x46;
            else if (between(image,10,29)) v=sub32(image,9);
            else if (window==WindowEditorEmpireMap) {
                focus=*c->focus;
                if (between(focus,1,8)) v=add32(focus,0x9d);
                else if (focus==10) v=0xa6;
                else goto reset_fresh;
            } else goto reset_fresh;
        }
        /* Native reloads clock and window after the callback, not elapsed. */
        now=*c->clock_ms; window=*c->window; *c->text_id=v;
        break;
    }
    case 0x11:
        image=*c->image_focus;
        if (image==10) *c->text_id=1;
        else if (image==11) *c->text_id=2;
        else {
            focus=*c->focus;
            if (!focus) goto reset;
            v=add32(sub32(*c->message_first,1),focus);
            *c->message_selected=v;
            if (v>=*c->message_count) goto reset;
        }
        break;
    case 5:
        if (*c->image_focus==11) {
            /* Native reads a menu word, but the result is discarded. */
            const volatile uint8_t *p=c->menu_records+(ptrdiff_t)*c->menu_record_id*80;
            *c->last_ms=now;
            (void)p[0]; (void)p[1];
            return 0;
        }
        goto reset;
    case 0x4e:
        v=c->briefing_resource(c->user);
        if (!v) goto reset_fresh;
        now=*c->clock_ms; window=*c->window; *c->text_id=add32(v,0x85); break;
    default: goto reset;
    }
    if (*c->mode!=2) { *c->last_ms=now; *c->text_id=0; return 0; }
    if (elapsed<150) { *c->text_id=0; return 0; }
    *c->panel_x=*c->anchor_x; *c->panel_aux=*c->anchor_aux;
    *c->panel_window=window; *c->panel_y=*c->anchor_y;
    *c->panel_reset=0; *c->panel_kind=0;
    if (!*c->redraw) *c->redraw=2;
    return 1;
reset_fresh:
    now=*c->clock_ms;
reset:
    *c->last_ms=now;
    return 0;
}
