#include "pharaoh/ui/tooltip_overlay_live.h"
#include "pharaoh/map/terrain_flags.h"
#include "pharaoh/building/building_type_ids.h"
#include "pharaoh/ui/window_ids.h"
#include "pharaoh/core/percentage_scale.h"
#include "pharaoh/runtime/status_log_format.h"
#include "pharaoh/scenario/player_record.h"
#include <stddef.h>

const PharaohTooltipOverlayRule pharaoh_tooltip_overlay_rules[52]={
    {1,1,0}, {1,1,0}, {0,0,0}, {1,1,0}, {1,1,0}, {1,1,0},
    {1,1,0}, {1,1,0}, {0,1,0}, {0,1,0}, {1,1,0}, {1,1,0},
    {1,1,0}, {1,1,0}, {1,1,0}, {1,1,0}, {1,1,0}, {1,1,0},
    {1,1,0}, {1,1,0}, {1,1,0}, {1,1,0}, {1,1,0}, {1,1,0},
    {1,1,0}, {1,1,0}, {1,1,0}, {0,0,0}, {0,0,1}, {2,1,0},
    {1,1,0}, {0,1,0}, {1,1,0}, {1,1,0}, {1,1,0}, {1,1,0},
    {1,1,0}, {1,1,0}, {1,1,0}, {1,1,0}, {1,1,0}, {1,1,0},
    {1,1,0}, {1,1,0}, {1,1,0}, {0,0,0}, {1,1,0}, {0,0,0},
    {1,1,0}, {0,1,0}, {1,1,0}, {0,0,0},
};
_Static_assert(sizeof(PharaohBuildingTypeRecord)==0x108,"native building stride");
_Static_assert(offsetof(PharaohBuildingTypeRecord,house_food_54)==0x54,"food offset");
_Static_assert(offsetof(PharaohBuildingTypeRecord,house_population)==0x1c,"population offset");
_Static_assert(offsetof(PharaohBuildingTypeRecord,native_e4)==0xe4,"risk offset");
_Static_assert(offsetof(PharaohHouseModel,food_types)==0x28,"model food offset");
/* The native inline strcpy measures the source first (repne scasb), then
   copies forward in dwords (rep movsd) and the remaining bytes (rep movsb),
   so an overlapping copy stops at the measured length. */
static void copy_cstr(char *d,const char *s){
    size_t n=0,i=0;while(s[n]!=0)++n;++n;
    for(;i+4<=n;i+=4){const char a=s[i],b=s[i+1],c=s[i+2],e=s[i+3];d[i]=a;d[i+1]=b;d[i+2]=c;d[i+3]=e;}
    for(;i<n;++i)d[i]=s[i];
}
static int32_t level(uint8_t v,int32_t base){return base+(v==0?0:v>=80?1:v>=20?2:3);}
static int32_t bands(int32_t v,int32_t base){return base+(v<=0?0:v<=200?1:v<=400?2:v<=600?3:v<=800?4:5);}
static int32_t percent(int32_t n,int32_t d){return pharaoh_scale_value_to_percent(n,d).value;}
static uint32_t can_import(const PharaohTooltipOverlayLive *c,int32_t r){
    const PharaohScenarioPlayerRuntime *p=(const PharaohScenarioPlayerRuntime *)(const void *)c->players+*c->current_player;
    return pharaoh_empire_can_import_resource_potentially(c->cities,c->limits,r,p->ra_trade_bonus_months,p->ra_trade_penalty_months,p->ra_trade_minor_penalty_months);
}
static void activate(const PharaohTooltipOverlayLive *c){
    int32_t x=*c->anchor_x,aux=*c->anchor_aux,y=*c->anchor_y;
    *c->panel_x=x;*c->panel_aux=aux;
    int32_t tile=*c->selected_tile,window=*c->window;
    *c->panel_y=y;*c->panel_reset=0;*c->panel_tile=tile;*c->panel_window=window;
    *c->text_id=1;*c->panel_kind=1;*c->redraw=1;
}
/* 004C9750 */
int32_t pharaoh_tooltip_handle_overlay_live(const PharaohTooltipOverlayLive *c){
    if(!*c->mode||*c->right_down||*c->window!=WindowCity||*c->suppress_flood==1)return 0;
    int32_t tile=*c->selected_tile;if(!tile)return 0;
    int32_t overlay=*c->overlay;
    if(overlay==0||overlay==1||overlay==2||overlay==3||overlay==5||overlay==6||overlay==7)return 0;
    int32_t id=0,raw_id=c->building_grid[tile];
    if(!(c->terrain[tile]&TerrainFlagRoad)&&c->buildings[raw_id].building_type!=BuildingFestivalSquare){
        id=pharaoh_building_follow_link(c->buildings,raw_id);overlay=*c->overlay;
    }
    const PharaohTooltipOverlayRule *rule=&c->rules[overlay];
    const PharaohBuildingTypeRecord *b=&c->buildings[id];
    if(rule->needs_building&&!id)return 0;
    if(rule->house_mode==1&&!b->house_size)return 0;
    if(rule->house_mode==2&&b->house_size)return 0;
    if(rule->needs_fertility&&!c->fertility[tile])return 0;
    int32_t len=0,entry=-1,v;
    pharaoh_text_select(c->selection,0x42,0);overlay=*c->overlay;
    switch(overlay){
    case 0x2d:
        if(id&&b->house_size){v=b->house_water_service;entry=v>=80?9:v>16?10:v>0?11:((c->terrain[tile]&0x2000u)||b->has_well_access)?3:2;}
        else{uint32_t t=c->terrain[tile];if(t&0x2000u)entry=3;else if(t&0x80u)entry=1;else return 0;}break;
    case 4:v=b->house_god_count;entry=12+(v<0?0:v>6?6:v);break;
    case 8:entry=bands(b->fire_risk,0x2e);break;
    case 9:entry=bands(b->damage_risk,0x34);break;
    case 10:v=b->native_e4;entry=v<=0?0x3a:v<=100?0x3b:v<=200?0x3c:v<=300?0x3d:v<500?0x3e:0x3f;break;
    case 11:v=b->house_entertainment;entry=0x40+(v<=0?0:v>=90?10:1+v/10);break;
    case 12:entry=level(b->house_booth_access,0x4b);break;
    case 13:entry=level(b->house_bandstand_access,0x4f);break;
    case 14:entry=level(b->house_pavilion_access,0x53);break;
    case 15:entry=level(b->house_senet_access,0x57);break;
    case 16:entry=level(b->house_zoo_access,0xa8);break;
    case 17:if(b->house_education_level<=2)entry=100+b->house_education_level;break;
    case 18:entry=level(b->house_school_access,0x13);break;
    case 19:entry=level(b->house_library_access,0x17);break;
    case 0x15:entry=level(b->house_physician_access,0x1f);break;
    case 0x17:entry=level(b->house_apothecary_access,0x23);break;
    case 0x16:v=b->house_dentist_access;entry=v==0?0x84:v<20?0x85:v<80?0x86:0x87;break;
    case 0x18:entry=level(b->house_mortuary_access,0x27);break;
    case 0x19:
        v=pharaoh_building_house_tax_income(c->buildings,id);
        if(v<=0)entry=b->tax_collector_service?0x2c:0x2b;
        else{len=pharaoh_status_log_integer_to_text(c->integer_text,v,0,0);copy_cstr(c->composed,c->integer_text);entry=0x2d;}break;
    case 0x2b:c->disease(c->user_data,id);break;
    case 0x30:c->malaria(c->user_data,id);break;
    case 0x21:c->goods(c->user_data,id,1,0,&len);break;
    case 0x22:c->goods(c->user_data,id,3,2,&len);break;
    case 0x23:c->goods(c->user_data,id,6,5,&len);break;
    case 0x24:c->goods(c->user_data,id,2,1,&len);break;
    case 0x25:c->goods(c->user_data,id,4,3,&len);break;
    case 0x27:c->goods(c->user_data,id,13,9,&len);break;
    case 0x28:c->goods(c->user_data,id,19,11,&len);break;
    case 0x29:c->goods(c->user_data,id,17,10,&len);break;
    case 0x2a:c->goods(c->user_data,id,15,8,&len);break;
    case 0x1a:{
        /* Native switch at 4CA37C maps resources 1..8 to sequential food slots. */
        int32_t pop=b->house_population;if(pop<=0)return 0;
        int32_t need=c->house_models[b->subtype].food_types?pop:0,amount=0;
        for(int32_t r=1;r<=8;++r)if(pharaoh_empire_can_produce_resource(c->supply,r)||can_import(c,r))amount+=b->house_food_54[r-1];
        if(!need)entry=0x68;
        else{v=percent(amount,need);entry=v>1000?7:v>=500?6:v>0?5:4;}break;}
    case 0x1b:v=c->desirability[tile];entry=v< -10?0xa2:v<0?0xa3:v<=15?0xa4:v<=40?0xa5:v<=70?0xa6:0xa7;break;
    case 0x1c:v=c->fertility[tile];entry=v==0?0x6d:v<25?0x6c:v<50?0x6b:v<75?0x6a:0x69;break;
    case 0x1d:v=percent(b->houses_covered,300);entry=b->houses_covered<=0?0x5e:v<=20?0x5f:v<=40?0x60:v<=60?0x61:v<=80?0x62:0x63;break;
    case 0x2c:if(!b->house_size)return 0;if(b->render_warning_087==1)entry=0x83;else if(b->render_warning_087==2)entry=0xac;else return 0;break;
    case 0x2e:if(!b->house_size||b->house_population!=0)return 0;entry=0x9c;break;
    case 0x1f:if(!c->problems(c->user_data,id))return 0;c->selection->current=0;activate(c);return 1;
    case 0x1e:case 0x31:case 0x33:return 0;
    case 0x32:entry=level(b->house_courthouse_access,0x9e);break;
    default:break;
    }
    if(entry>=0)pharaoh_text_select(c->selection,0x42,entry);
    if(c->selection->current)copy_cstr(c->composed+len,c->selection->current);
    activate(c);return 1;
}
