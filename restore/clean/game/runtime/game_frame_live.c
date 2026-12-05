#include "pharaoh/runtime/game_frame_live.h"
#include "pharaoh/ui/window_ids.h"

static void select_cursor(const PharaohGameFrameLive *c,uint32_t selector)
{
    pharaoh_cursor_select(c->window,c->cursor_operations,selector);
}
static int32_t can_transport(const PharaohGameFrameLive *c,int32_t id,int land)
{
    PharaohTransportCursorGrid grid=*c->transport_grid;
    grid.current_column=*c->transport_column;
    grid.current_row=*c->transport_row;
    grid.tile_origin=*c->transport_origin;
    PharaohTransportCursorContext ctx={*c->transport_enabled,&grid};
    return land?pharaoh_transport_cursor_can_land(&ctx,id):
        pharaoh_transport_cursor_can_embark(&ctx,id);
}
static int32_t fighter(const PharaohGameFrameLive *c)
{
    return pharaoh_fighter_at_grid_offset(c->transport_grid,*c->selected_tile);
}
/* The cursor block of native 0x004D6B60 (its 0x004CF460 calls). */
void GameFrameUpdateCursor(const PharaohGameFrameLive *c)
{
    uint32_t selector=0;
    int32_t id;
    switch(*c->window_id) {
    case 0x1e: {
        int32_t found=fighter(c);
        const PharaohFrameFormationLive *f=c->formations+*c->selected_formation;
        if(found!=0) selector=f->native_0c==12?8u:9u;
        else switch(f->native_32) {
            case 1: selector=11; break;
            case 2: selector=12; break;
            case 3: selector=13; break;
            case 4: selector=14; break;
            case 15: selector=15; break;
            default: selector=1; break;
        }
        break;
    }
    case 0x49: selector=10; break;
    case 1: selector=*c->editor_tool==9?2u:0u; break;
    case 0x1f:
        id=*c->selected_transport;
        /* Native keeps the original ID even after selecting the default cursor. */
        if(id<=0) select_cursor(c,0);
        switch(c->walkers[id].action_state) {
        case 9:
            if(can_transport(c,id,0)!=0) selector=5;
            else selector=can_transport(c,id,1)!=0?4u:18u;
            break;
        case 10: selector=16; break;
        case 11:
            if(*c->transport_enabled!=0) selector=18;
            else if(can_transport(c,id,0)!=0) selector=5;
            else if(can_transport(c,id,1)!=0) selector=4;
            else return;
            break;
        case 12: selector=can_transport(c,id,0)!=0?5u:18u; break;
        case 13: selector=can_transport(c,id,1)!=0?4u:18u; break;
        case 20: if(*c->transport_enabled==0) return; selector=6; break;
        default: selector=3; break;
        }
        break;
    case 0x20:
        if(fighter(c)!=0) { selector=9; break; }
        id=*c->selected_ship;
        if(id<=0) select_cursor(c,0);
        switch(c->walkers[id].action_state) {
        case 10: selector=17; break;
        case 20: if(*c->ship_enabled==0) return; selector=7; break;
        case 23: selector=3; break;
        default: selector=0; break;
        }
        break;
    default: break;
    }
    select_cursor(c,selector);
}
void pharaoh_game_frame_live(const PharaohGameFrameLive *c)
{
    const PharaohGameFrameOperationsLive *o=c->operations;
    void *u=o->user_data;
    PharaohFrameMessageLive msg;
    *c->frame_counter+=1u;
    *c->current_tick=o->time_get_time(u);
    pharaoh_animation_frame_state_update(c->animation,*c->current_tick);
    int32_t ticks=pharaoh_game_tick_gate_poll(c->tick_gate,c->tick_operations);
    for(int32_t i=0;i<ticks;i++) {
        *c->simulation_counter+=1u;
        pharaoh_simulation_tick_run(c->simulation);
        if(*c->simulation_running!=0) {
            if(o->peek_message(u,&msg,0,0x205,0x205,0)!=0) {
                while(o->peek_message(u,&msg,0,0x200,0x209,1)!=0) {}
                while(o->peek_message(u,&msg,0,0x100,0x108,1)!=0) {}
                *c->simulation_running=0;
                ticks=0;
            } else if(*c->simulation_running==0) ticks=0;
        } else ticks=0;
        /* Autosave is called even on the iteration that cancels simulation. */
        pharaoh_autosave_dispatch(c->autosave,c->autosave_operations);
    }
    o->mouse_update(u);
    o->background(u,0);
    o->invalidate_view(u);
    o->render_dispatch(u);
    o->input_dispatch(u);
    o->reset_input(u);
    o->update_004c8750(u);
    o->update_004c9750(u);
    o->topbar(u,0);
    o->sidebar(u,1);
    o->update_004e2720(u);
    if(*c->pending!=0) {
        o->pending_prepare(u);
        if(*c->pending_window==WindowTooltip) o->city_mouse_select(u);
        o->pending_commit(u);
    }
    o->update_00536620(u);
    if(*c->capture_active!=0) {
        uint32_t arg=*c->capture_argument;
        if((uint8_t)pharaoh_quicktime_stub_000200dd(c->quicktime,&arg)!=0)
            o->close_capture(u);
    }
    if(*c->capture_active==0) o->refresh(u,0);
    o->city_sound(u);
    GameFrameUpdateCursor(c);
    const PharaohFramePlayerLive *p=c->players+*c->current_player;
    if(p->enemies<=15 && p->boats_out<=4) {
        if(*c->battle_active==1) {
            *c->music_fade_requested=1;
            *c->battle_active=0;
        }
        if(pharaoh_digital_sound_stream_is_playing(c->sound,0,c->sound_operations)==0 &&
            *c->music_blocked==0) {
            if(*c->window_id!=WindowCity) goto ambient;
            o->music_update(u);
        }
    } else if(*c->battle_enabled!=0 && *c->battle_active==0 && *c->sound_enabled!=0) {
        (void)pharaoh_digital_sound_stream_play(c->sound,c->battle_music_path,0,0,c->sound_operations);
        *c->battle_active=1;
    }
    if(*c->window_id==WindowCity && pharaoh_crt_random_next(c->random)*50u/32768u==1u)
        o->random_ambient(u);
ambient:
    if(*c->locusts==0 && *c->event_78d7a0==0 && *c->event_78d7a8==0) {
        if(*c->ambient_fade!=0) pharaoh_sound_stream_fade_down(c->fade,2);
        else {
            uint8_t w=*c->window_id;
            if(w==1 || w==9 || w==5) o->ambient_update(u);
            else if(pharaoh_digital_sound_stream_is_playing(c->sound,2,c->sound_operations)!=0)
                pharaoh_digital_sound_stream_close(c->sound,2,c->sound_operations);
        }
    }
    if(*c->music_fade_requested!=0) pharaoh_sound_stream_fade_down(c->fade,0);
    if(*c->speech_fade_requested!=0) pharaoh_sound_stream_fade_down(c->fade,1);
}
