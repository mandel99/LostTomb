#include "pharaoh/ui/building_info_panels.h"

enum { GROUP_TERRAIN=41, GROUP_HINTS=13, GROUP_HOUSE=127, GROUP_VACANT=128,
    TEXT_NO_PEOPLE=0, TEXT_RIGHT_CLICK=1, TEXT_OCCUPANTS=20, TEXT_TOO_MANY=21,
    TEXT_ROOM=22, TEXT_NO_TAX=23, TEXT_TAX_GENERATED=24, TEXT_TAX_SO_FAR=25,
    TEXT_NO_CRIME=26, TEXT_THIEVES=32, TEXT_HUTS_NEED_FOOD=33,
    TEXT_INFECTED=107, TEXT_FROGS=109, TEXT_VACANT=1, TEXT_NO_ROAD=2,
    GOOD_LABOR_ACCESS=40, EMPLOYEES_NEEDED=1, NO_PEOPLE_CITY=2,
    NO_WORKERS_NEARBY=3, POOR_ACCESS=4, LABOR_SHIFT_ALLOCATED=5, LABOR_SHIFT=6 };

static void emit(PharaohBuildingInfoContext *c,enum PharaohBuildingInfoCommandKind kind,
    int32_t group,int32_t text,int32_t value,int32_t x,int32_t y)
{ PharaohBuildingInfoCommand q={kind,group,text,value,x,y};c->emit(c->user_data,&q); }
static const PharaohInfoWalker *get_walker(const PharaohBuildingInfoContext *c,int32_t id)
{ return id>0&&(size_t)id<c->walker_capacity?&c->walkers[id]:0; }

/* Partial typed dispatch reconstruction of Pharaoh.exe 0x004F94A0. */
void pharaoh_building_info_draw_foreground(PharaohBuildingInfoContext *c)
{
    if(c->mode==c->mode_terrain)c->draw_terrain_foreground(c->user_data);
    else if(c->mode==c->mode_legion)c->draw_legion_foreground(c->user_data);
    else if(c->mode==c->mode_building)c->draw_building_foreground(c->user_data);
}
/* Partial typed input reconstruction of Pharaoh.exe 0x004F96E0. */
void pharaoh_building_info_handle_input(PharaohBuildingInfoContext *c)
{
    c->focus_primary=0;
    if(c->right_released){c->handle_right_click(c->user_data);return;}
    if(c->handle_window_buttons(c->user_data)||c->mode==c->mode_none)return;
    if(c->mode==c->mode_legion){c->button_row(c->user_data,c->mode_legion,&c->focus_primary);c->button_row(c->user_data,-c->mode_legion,&c->focus_secondary);return;}
    if(c->mode==c->mode_transport||c->mode==c->mode_warship){c->button_row(c->user_data,c->mode,&c->focus_primary);return;}
    if(c->walker_drawn){c->handle_walker_list(c->user_data);return;}
    if(c->mode==c->mode_building)c->handle_building_buttons(c->user_data);
}
/* Partial semantic UI reconstruction of Pharaoh.exe 0x004FA4A0. */
void pharaoh_building_info_draw_no_info(PharaohBuildingInfoContext *c)
{ emit(c,PHARAOH_INFO_PANEL,0,0,0,0,0);emit(c,PHARAOH_INFO_TITLE,GROUP_TERRAIN,TEXT_NO_PEOPLE,0,0,10);emit(c,PHARAOH_INFO_HINT,GROUP_HINTS,TEXT_RIGHT_CLICK,0,0,c->height_blocks*16-22); }
/* Partial semantic UI reconstruction of Pharaoh.exe 0x004FA780. */
void pharaoh_building_info_draw_walker_list(PharaohBuildingInfoContext *c)
{
    emit(c,PHARAOH_INFO_INNER_PANEL,0,0,c->walker_count,16,36);
    if(c->walker_count<=0){emit(c,PHARAOH_INFO_TEXT,GROUP_TERRAIN,TEXT_NO_PEOPLE,0,0,60);c->walker_drawn=1;return;}
    for(int32_t i=0;i<c->walker_count;++i)emit(c,PHARAOH_INFO_WALKER_PICTURE,0,i,c->walker_ids[i],i*70,i==c->selected_walker);
    pharaoh_building_info_draw_walker_info(c,c->walker_ids[c->selected_walker]);c->walker_drawn=1;
}
/* Partial typed classification reconstruction of Pharaoh.exe 0x004FAB20. */
void pharaoh_building_info_draw_walker_info(PharaohBuildingInfoContext *c,int32_t id)
{ const PharaohInfoWalker *w=get_walker(c,id);if(w){emit(c,PHARAOH_INFO_INNER_PANEL,0,0,id,16,36);c->draw_walker_class(c->user_data,w);} }

static int32_t crime_text(const PharaohBuildingInfoContext *c,int32_t sentiment)
{ for(size_t i=0;i<c->crime_threshold_count;++i)if(sentiment>=c->crime_thresholds[i])return TEXT_NO_CRIME+(int32_t)i;return TEXT_THIEVES; }
/* Partial semantic UI reconstruction of Pharaoh.exe 0x004FC150. */
void pharaoh_house_draw_population(PharaohBuildingInfoContext *c,int32_t y)
{
    const PharaohInfoBuilding *b=c->building;emit(c,PHARAOH_INFO_ICON,0,0,13,34,y+4);emit(c,PHARAOH_INFO_NUMBER,0,0,b->population,50,y+14);emit(c,PHARAOH_INFO_TEXT,GROUP_HOUSE,TEXT_OCCUPANTS,0,50,y+14);
    if(b->population_room<0){emit(c,PHARAOH_INFO_NUMBER,0,0,-b->population_room,50,y+14);emit(c,PHARAOH_INFO_TEXT,GROUP_HOUSE,TEXT_TOO_MANY,0,50,y+14);}else if(b->population_room>0){emit(c,PHARAOH_INFO_TEXT,GROUP_HOUSE,TEXT_ROOM,0,50,y+14);emit(c,PHARAOH_INFO_NUMBER,0,0,b->population_room,50,y+14);}
}
/* Partial semantic UI reconstruction of Pharaoh.exe 0x004FC2D0. */
void pharaoh_house_draw_taxes(PharaohBuildingInfoContext *c,int32_t y)
{ const PharaohInfoBuilding *b=c->building;if(!b->tax_coverage){emit(c,PHARAOH_INFO_TEXT,GROUP_HOUSE,TEXT_NO_TAX,0,36,y);return;}emit(c,PHARAOH_INFO_TEXT,GROUP_HOUSE,TEXT_TAX_GENERATED,0,36,y);emit(c,PHARAOH_INFO_AMOUNT,0,0,b->tax_income,36,y);emit(c,PHARAOH_INFO_TEXT,GROUP_HOUSE,TEXT_TAX_SO_FAR,0,36,y); }
/* Partial semantic UI reconstruction of Pharaoh.exe 0x004FC3B0. */
void pharaoh_house_draw_crime(PharaohBuildingInfoContext *c,int32_t y)
{ emit(c,PHARAOH_INFO_TEXT,GROUP_HOUSE,crime_text(c,c->building->sentiment),0,36,y); }
/* Partial semantic UI reconstruction of Pharaoh.exe 0x0050EFB0. */
void pharaoh_house_draw_vacant_lot(PharaohBuildingInfoContext *c)
{ emit(c,PHARAOH_INFO_TITLE,GROUP_VACANT,0,0,0,8);emit(c,PHARAOH_INFO_HINT,GROUP_HINTS,TEXT_RIGHT_CLICK,0,0,c->height_blocks*16-22);pharaoh_building_info_draw_walker_list(c);emit(c,PHARAOH_INFO_TEXT,GROUP_VACANT,c->closest_road?TEXT_VACANT:TEXT_NO_ROAD,0,0,c->height_blocks*16-113); }

static int32_t employment_text(const PharaohBuildingInfoContext *c,int32_t laborers)
{
    const PharaohInfoBuilding *b=c->building;if(b->num_workers>=laborers)return b->houses_covered<GOOD_LABOR_ACCESS?POOR_ACCESS:EMPLOYEES_NEEDED;
    if(c->city_population<1)return NO_PEOPLE_CITY;if(b->houses_covered<1)return NO_WORKERS_NEARBY;if(b->houses_covered<GOOD_LABOR_ACCESS)return POOR_ACCESS;
    return c->labor_allocated[b->labor_category]>0?LABOR_SHIFT_ALLOCATED:LABOR_SHIFT;
}
/* Partial semantic UI reconstruction of Pharaoh.exe 0x004FC4F0. */
void pharaoh_building_draw_farm_workers(PharaohBuildingInfoContext *c,int32_t y,int32_t floodplain)
{ if(!floodplain){pharaoh_building_draw_employment(c,y,c->model_laborers);return;}emit(c,PHARAOH_INFO_TEXT,0,c->building->num_workers?6:5,0,65,y+10);emit(c,PHARAOH_INFO_ICON,0,0,14,40,y+6); }
/* Partial semantic UI reconstruction of Pharaoh.exe 0x004FC5C0. */
void pharaoh_building_draw_employment(PharaohBuildingInfoContext *c,int32_t y,int32_t laborers)
{ int32_t text=employment_text(c,laborers);emit(c,PHARAOH_INFO_ICON,0,0,14,40,y+6);emit(c,PHARAOH_INFO_AMOUNT,0,0,c->building->num_workers,60,y+(text==EMPLOYEES_NEEDED?16:10));emit(c,PHARAOH_INFO_NUMBER,0,0,laborers,70,y+(text==EMPLOYEES_NEEDED?16:10));if(text!=EMPLOYEES_NEEDED)emit(c,PHARAOH_INFO_TEXT,0,text,0,70,y+26); }

/* Partial typed C reconstruction of Pharaoh.exe 0x0050E3C0. */
int32_t pharaoh_house_trade_goods(const PharaohHouseTradeContext *c,int32_t *counts,int32_t imports)
{
    if(!imports){if(c->can_produce_gems)counts[0]=1;}else if(c->luxury_industry_count<1)counts[0]=1;
    for(size_t i=1;i<c->city_count;++i){const PharaohTradeCity *city=&c->cities[i];if(city->in_use&&city->trading&&city->sells_luxury&&city->has_limit)++counts[city->luxury_slot];}
    if(imports)for(size_t i=1;i<c->city_count;++i){const PharaohTradeCity *city=&c->cities[i];if(city->in_use&&c->imports_luxury&&city->sells_luxury&&city->has_limit)counts[city->luxury_slot]=0;}
    int32_t count=0;for(int32_t i=0;i<16;++i)if(counts[i])++count;return count;
}
/* Partial semantic UI reconstruction of Pharaoh.exe 0x0050E570. */
void pharaoh_house_draw(PharaohBuildingInfoContext *c)
{
    const PharaohInfoBuilding *b=c->building;if(b->population<1&&!b->sick){pharaoh_house_draw_vacant_lot(c);return;}
    emit(c,PHARAOH_INFO_TITLE,0,b->type,0,0,10);emit(c,PHARAOH_INFO_INNER_PANEL,0,0,10,0,148);
    pharaoh_house_draw_population(c,154);pharaoh_house_draw_taxes(c,194);pharaoh_house_draw_crime(c,214);
    if(!b->food_types)emit(c,PHARAOH_INFO_TEXT,GROUP_HOUSE,TEXT_HUTS_NEED_FOOD,0,36,234);c->draw_house_inventory(c->user_data,b);
    if(b->sick==c->sick_disease||b->sick==c->sick_frogs){emit(c,PHARAOH_INFO_TEXT,GROUP_HOUSE,b->sick==c->sick_disease?TEXT_INFECTED:TEXT_FROGS,0,36,76);emit(c,PHARAOH_INFO_AMOUNT,0,0,b->sick_months,36,76);return;}
    c->draw_house_evolve(c->user_data,b);
}
