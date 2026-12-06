#include "pharaoh/ui/ship_panels.h"
enum {
    PHARAOH_BOAT_ORDER_TYPE_MASK = 0x0fff,
    PHARAOH_BOAT_ORDER_FOR_CITY = 0x1000,
    PHARAOH_BOAT_ORDER_REPAIR = 0x2000,
    PHARAOH_BOAT_ORDER_KIND_MASK = 0xf000,
    PHARAOH_FISHING_ACTION_OUT = 9,
    PHARAOH_FISHING_ACTION_FISHING = 10,
    PHARAOH_FISHING_ACTION_BACK = 11,
    PHARAOH_FISHING_ACTION_DOCKED = 12,
    PHARAOH_FISHING_ACTION_RETURNING = 13,
    PHARAOH_WALKER_FISHING_BOAT = 25,
    PHARAOH_DOCK_TEXT_SERVICING = 2,
    PHARAOH_DOCK_TEXT_WAITING = 6
};
int32_t pharaoh_ship_ferry_status(const PharaohShipPanelState *s,const PharaohShipPanelRules *r)
{
    if(s->linked_building_id<1)return r->ferry_no_landing;
    if(!s->linked_building_has_road)return r->ferry_no_road;
    return s->linked_workers!=0 ? -1 : r->ferry_no_workers;
}
int32_t pharaoh_ship_fishing_status(const PharaohShipPanelState *s,const PharaohShipPanelRules *r)
{
    if(s->fish_mothballed)return r->fishing_halted;
    if(s->fishing_action<PHARAOH_FISHING_ACTION_OUT)return r->fishing_waiting_for_boat;
    if(s->fishing_action==r->fishing_action_out)return r->fishing_out;
    if(s->fishing_action==r->fishing_action_fishing)return r->fishing_active;
    if(s->fishing_action==r->fishing_action_back)return r->fishing_back;
    if(s->fishing_action==r->fishing_action_returning)return r->fishing_catch;
    if(s->fishing_action==r->fishing_action_docked)return s->sweep_countdown<1?r->fishing_resting:r->fishing_polluted;
    return r->fishing_no_ground;
}
int32_t pharaoh_shipwright_status(const PharaohShipPanelState *s,const PharaohShipPanelRules *r)
{
    if((s->boat_order&r->order_kind_mask)==r->order_none){
        if(!s->boat_needed)return r->shipwright_no_demand;
        return s->timber_stored<r->wood_per_boat&&s->needed_boat_type!=r->fishing_boat_type?r->shipwright_needs_wood:-1;
    }
    if((s->boat_order&PHARAOH_BOAT_ORDER_KIND_MASK)==PHARAOH_BOAT_ORDER_FOR_CITY){
        if(s->timber_stored<r->wood_per_boat&&(s->boat_order&PHARAOH_BOAT_ORDER_TYPE_MASK)!=PHARAOH_WALKER_FISHING_BOAT)return r->shipwright_needs_wood;
        return r->shipwright_building;
    }
    if((s->boat_order&PHARAOH_BOAT_ORDER_KIND_MASK)==PHARAOH_BOAT_ORDER_REPAIR)
        return s->timber_stored<1?r->shipwright_repair_needs_wood:r->shipwright_repairing;
    return -1;
}
int32_t pharaoh_ship_dock_status(const PharaohShipPanelState *s,const PharaohShipPanelRules *r)
{ return (s->dock_ship_id==0?PHARAOH_DOCK_TEXT_WAITING:PHARAOH_DOCK_TEXT_SERVICING)+pharaoh_dock_staff_step(s,r); }
int32_t pharaoh_dock_staff_step(const PharaohShipPanelState *s,const PharaohShipPanelRules *r)
{
    if(s->worker_percentage<1)return 0;
    if(s->worker_percentage<r->dock_staff_few)return 1;
    return s->worker_percentage<r->dock_staff_most?2:3;
}

static void panel_emit(PharaohShipPanelDrawContext *c,
    enum PharaohShipPanelCommandKind kind,int32_t group,int32_t text,
    int32_t value,int32_t x,int32_t y)
{
    PharaohShipPanelCommand command={kind,group,text,value,x,y};
    c->emit(c->user_data,&command);
}
static void panel_start(PharaohShipPanelDrawContext *c)
{ panel_emit(c,PHARAOH_SHIP_PANEL_START,c->group,c->title_text,c->help,0,0); }
static void panel_workers(PharaohShipPanelDrawContext *c)
{ panel_emit(c,PHARAOH_SHIP_PANEL_WORKERS,0,0,0,0,0); }
static void panel_wharf(PharaohShipPanelDrawContext *c)
{
    panel_start(c);
    if(!c->state.linked_building_has_road)panel_emit(c,PHARAOH_SHIP_PANEL_NO_ROAD,0,0,0,0,0);
    panel_emit(c,PHARAOH_SHIP_PANEL_TEXT,c->group,c->description_text,0,0,0);panel_workers(c);
}

/* Complete semantic UI translation of Pharaoh.exe 0x00502F70. */
void pharaoh_ship_panel_draw_shipwright(PharaohShipPanelDrawContext *c)
{
    int32_t text; panel_start(c);panel_emit(c,PHARAOH_SHIP_PANEL_ICON,0,0,c->resource_icon,0,0);
    panel_emit(c,PHARAOH_SHIP_PANEL_AMOUNT,c->group,0,c->state.timber_stored<1?0:c->state.timber_stored,0,0);
    if(!c->state.linked_building_has_road)panel_emit(c,PHARAOH_SHIP_PANEL_NO_ROAD,0,0,0,0,0);
    else if((text=pharaoh_shipwright_status(&c->state,c->rules))>=0){
        if((c->state.boat_order&c->rules->order_kind_mask)==c->rules->order_kind_for_city)
            panel_emit(c,PHARAOH_SHIP_PANEL_AMOUNT,c->group,0,c->state.shipyard_progress*100/c->rules->progress_max,0,0);
        panel_emit(c,PHARAOH_SHIP_PANEL_TEXT,c->group,text,0,0,0);
    }
    panel_workers(c);
}
/* Complete semantic UI translation of Pharaoh.exe 0x00503360. */
void pharaoh_ship_panel_draw_dock(PharaohShipPanelDrawContext *c)
{ panel_start(c);if(!c->state.linked_building_has_road)panel_emit(c,PHARAOH_SHIP_PANEL_NO_ROAD,0,0,0,0,0);else panel_emit(c,PHARAOH_SHIP_PANEL_TEXT,c->group,pharaoh_ship_dock_status(&c->state,c->rules),0,0,0);panel_workers(c); }
/* Complete semantic UI translation of Pharaoh.exe 0x005035F0. */
void pharaoh_ship_panel_draw_fishing_wharf(PharaohShipPanelDrawContext *c)
{ panel_start(c);panel_emit(c,PHARAOH_SHIP_PANEL_ICON,0,0,c->resource_icon,0,0);if(!c->state.linked_building_has_road)panel_emit(c,PHARAOH_SHIP_PANEL_NO_ROAD,0,0,0,0,0);else panel_emit(c,PHARAOH_SHIP_PANEL_TEXT,c->group,pharaoh_ship_fishing_status(&c->state,c->rules),0,0,0);panel_workers(c); }
/* Complete semantic UI translation of Pharaoh.exe 0x00503940. */
void pharaoh_ship_panel_draw_transport_wharf(PharaohShipPanelDrawContext *c){panel_wharf(c);}
/* Complete semantic UI translation of Pharaoh.exe 0x00503AA0. */
void pharaoh_ship_panel_draw_warship_wharf(PharaohShipPanelDrawContext *c){panel_wharf(c);}
/* Complete semantic UI translation of Pharaoh.exe 0x00503C00. */
void pharaoh_ship_panel_draw_ferry(PharaohShipPanelDrawContext *c)
{ int32_t text;panel_start(c);if(!c->state.linked_building_has_road)panel_emit(c,PHARAOH_SHIP_PANEL_NO_ROAD,0,0,0,0,0);else if((text=pharaoh_ship_ferry_status(&c->state,c->rules))>=0)panel_emit(c,PHARAOH_SHIP_PANEL_TEXT,c->group,text,0,0,0);panel_workers(c); }

/* Complete semantic UI translation of Pharaoh.exe 0x0050F320. */
void pharaoh_ship_panel_draw_boat(PharaohShipPanelDrawContext *c)
{
    panel_emit(c,PHARAOH_SHIP_PANEL_TITLE,c->group,c->title_text,c->help,0,0);
    panel_emit(c,PHARAOH_SHIP_PANEL_LINE,c->group,c->hull_label,0,0,c->hull_y);
    panel_emit(c,PHARAOH_SHIP_PANEL_LINE,c->group,c->hull_text(c->user_data,c->ship,0),0,1,c->hull_y);
    if(c->ship->troops_on_board)panel_emit(c,PHARAOH_SHIP_PANEL_COMPANY,0,0,c->ship->formation_id,0,0);
    for(int32_t order=0;order<c->order_count;++order){int32_t image=c->order_image_base+order;if(order==c->third_order&&c->ship->troops_on_board)image=c->order_image_base+c->embarked_image;else if(order==c->return_order&&c->ship->docked)image=c->order_image_base+c->docked_return_image;panel_emit(c,PHARAOH_SHIP_PANEL_ORDER_IMAGE,0,order,image,order,0);}
    panel_emit(c,PHARAOH_SHIP_PANEL_ORDERS,0,0,c->ship->id,0,0);
}
/* Complete semantic UI translation of Pharaoh.exe 0x0050FCA0. */
void pharaoh_ship_panel_draw_ship(PharaohShipPanelDrawContext *c)
{
    panel_emit(c,PHARAOH_SHIP_PANEL_TITLE,c->group,c->title_text,c->help,0,0);
    panel_emit(c,PHARAOH_SHIP_PANEL_LINE,c->group,c->hull_label,0,0,c->hull_y);
    panel_emit(c,PHARAOH_SHIP_PANEL_LINE,c->group,c->hull_text(c->user_data,c->ship,1),0,1,c->hull_y);
    panel_emit(c,PHARAOH_SHIP_PANEL_LINE,c->group,c->crew_label,0,0,c->crew_y);
    panel_emit(c,PHARAOH_SHIP_PANEL_LINE,c->group,c->crew_text(c->user_data,c->ship),0,1,c->crew_y);
    for(int32_t order=0;order<c->order_count;++order){int32_t image=c->order_image_base+order;if(order==c->return_order&&c->ship->docked)image=c->order_image_base+c->docked_return_image;panel_emit(c,PHARAOH_SHIP_PANEL_ORDER_IMAGE,0,order,image,order,0);}
    panel_emit(c,PHARAOH_SHIP_PANEL_ORDERS,0,0,c->ship->id,0,0);
}
