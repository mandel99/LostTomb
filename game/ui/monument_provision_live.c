#include "pharaoh/ui/monument_provision_live.h"
#include "pharaoh/monuments/provision_kinds.h"
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/events/event_queries.h"
#include "pharaoh/building/building_type_ids.h"
#include "pharaoh/monuments/definitions.h"

/* PE tables 0052C4B4 and 0052C4DC/0052C4F0/0052C504/0052C518.
 * All four 12-byte selectors are identical. Zero selects the special branch. */
static const uint8_t resource_skip[30]={0,1,1,1,1,1,1,0,1,0,1,1,0,1,0,1,0,0,0,0,1,1,0,0,0,0,1,0,1,0};
static const uint8_t unit_default[12]={0,0,0,1,1,1,0,1,1,1,1,0};
static int32_t add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t sub(int32_t a,int32_t b){return (int32_t)((uint32_t)a-(uint32_t)b);}
static int32_t mul(int32_t a,int32_t b){return (int32_t)((uint32_t)a*(uint32_t)b);}
static const PharaohScenarioPlayerRuntime *player(const PharaohMonumentProvisionLive *c){return (const PharaohScenarioPlayerRuntime *)(const void *)c->players+*c->current_player;}
static int special(int r){return r>=24 && r<=35 && !unit_default[r-24];}
static int single_units(int r){return special(r)||r==10||r==28;}
static int32_t row_y(const PharaohMonumentProvisionLive *c,int32_t y){return add(add(*c->g->panel_y,y),0x42);}
static void text(const PharaohMonumentProvisionLive *c,int group,int entry,int32_t x,int32_t y){
    c->draw->text(c->draw->user_data,group,entry,x,y,c->g->fonts[PHARAOH_FONT_HEADING],0,*c->g->origin_x,*c->g->origin_y);
}
static void number(const PharaohMonumentProvisionLive *c,int32_t value,int32_t x,int32_t y){
    c->draw->number(c->draw->user_data,value,0x40,c->number_suffix,x,y,c->g->fonts[PHARAOH_FONT_HEADING],0,*c->g->origin_x,*c->g->origin_y);
}
static void text_rect(const PharaohMonumentProvisionLive *c,int entry,int row,int font,int dx,int dy){
    c->draw->text_rect(c->draw->user_data,0xc7,entry,c->buttons[row].rect,font,0,dx,dy,*c->g->origin_x,*c->g->origin_y);
}
static void number_rect(const PharaohMonumentProvisionLive *c,int32_t value,const char *suffix,int row,int font,int dy){
    c->number_rect(c->draw->user_data,value,0x40,suffix,c->buttons[row].rect,font,0,add(*c->g->text_width,8),dy);
}
static void highlight(const PharaohMonumentProvisionLive *c,int row){
    if(*c->g->focus==row+1)c->draw->border_rect(c->draw->user_data,0,c->buttons[row].rect,0xf800,0,0);
}
static int completed_wait(const PharaohMonumentProvisionLive *c){return player(c)->reserved_wait_flag==0 && player(c)->reserved_wait_months>=12;}

typedef struct MonumentLine {int32_t message,detail,percent,provided,needed;} MonumentLine;
/* 0052C534: non-pyramid definition subkind dispatch. */
static MonumentLine monument_line(const PharaohMonumentProvisionLive *c,int slot,int row,const PharaohMonumentDefinition *def){
    MonumentLine m={0,0,100,0,0};
    const int32_t started=player(c)->monument_definition_ids[slot];
    if(def->kind==MonumentKindPyramid){
        /* 0052C524: subkind 1,2,3,4 -> 15,5,10,0; default 20. */
        int base=20;
        switch(def->subkind){case PyramidStyleBent:base=15;break;case PyramidStyleMudbrick:base=5;break;case PyramidStyleStepped:base=10;break;case PyramidStylePyramid:base=0;break;default:break;}
        if(!started){m.message=base+14;m.detail=base+15;return m;}
        PharaohPyramidProgressReport report;
        pharaoh_pyramid_build_progress_report(c->pyramid,player(c)->monument_building_ids[slot],&report);
        if(report.percent<100){m.percent=report.percent;m.message=base+16;m.detail=13;highlight(c,row);}
        else m.message=base+(completed_wait(c)?17:18);
        return m;
    }
    int subkind=def->subkind;
    int base;
    switch(subkind){
        case MonumentSphinx:base=0x27;break;case MonumentObelisk:base=0x2b;break;case MonumentSunTemple:base=0x2f;break;
        case MonumentPharosLighthouse:base=0x43;break;case MonumentAlexandriaLibrary:base=0x3b;break;case MonumentCaesareum:base=0x3f;break;
        case MonumentSmallRoyalTomb:base=0x4b;break;case MonumentMediumRoyalTomb:base=0x4f;break;case MonumentLargeRoyalTomb:base=0x53;break;
        case MonumentGrandRoyalTomb:base=0x57;break;case MonumentAbuSimbel:base=0x47;break;default:base=0x33;break;
    }
    if(!started){
        m.message=base;m.detail=base+1;
        if(subkind==MonumentObelisk){
            int32_t type=pharaoh_scenario_monument_slot_obelisk_type(c->definitions,c->goal_definitions,slot);
            m.needed=type==BuildingSmallObelisk?10000:20000;
            m.provided=(int32_t)player(c)->resources_stored[PHARAOH_RESOURCE_GRANITE];
        }else if(subkind==MonumentSunTemple){m.needed=22000;m.provided=(int32_t)player(c)->resources_stored[PHARAOH_RESOURCE_SANDSTONE];}
        else if(base==0x33){m.needed=24000;m.provided=(int32_t)player(c)->resources_stored[PHARAOH_RESOURCE_SANDSTONE];}
        return m;
    }
    int32_t building=player(c)->monument_building_ids[slot];
    int32_t progress;
    switch(subkind){
        case 1:progress=mul(player(c)->sphinx_stage,100)/16;break;
        case 2:progress=((const uint8_t *)&c->buildings[building])[0x55];break;
        case 3:progress=pharaoh_sun_temple_progress(c->complex,building,0);break;
        case 5:progress=pharaoh_lighthouse_progress(c->lighthouse,building,0);break;
        case 6:progress=pharaoh_library_progress(c->library,building,0);break;
        case 7:progress=pharaoh_caesareum_progress(c->caesareum,building,0);break;
        case 10:progress=pharaoh_small_royal_tomb_progress(c->small_tomb,building,0);break;
        case 11:progress=pharaoh_medium_royal_tomb_progress(c->medium_tomb,building,0);break;
        case 12:progress=pharaoh_large_royal_tomb_progress(c->large_tomb,building,0);break;
        case 13:progress=pharaoh_grand_royal_tomb_progress(c->grand_tomb,building,0);break;
        case 14:progress=pharaoh_abu_simbel_progress(c->buildings,building,0);break;
        default:progress=pharaoh_mausoleum_progress(c->complex,building,0);break;
    }
    if(progress<100){
        m.percent=progress;m.message=base+2;m.detail=13;
        /* Default mausoleum deliberately does not draw this border. */
        if(base!=0x33)highlight(c,row);
    }else if(base==0x33)m.message=base+(completed_wait(c)?3:4);
    else m.message=base+3;
    return m;
}

/* 0052B6D0. Native resource rows and monument rows use different counters:
 * the monument list starts at button index five even if more resource rows were drawn. */
void pharaoh_monument_provision_draw_live(const PharaohMonumentProvisionLive *c){
    const PharaohWindowGlobals *g=c->g;const PharaohWindowDrawOperations *o=c->draw;
    if(pharaoh_monument_count_provision_kinds(c->required,0)!=0){
        int row=0;int32_t y=0;
        for(int r=1;r<=30;++r){
            if(resource_skip[r-1]||c->required[r]<=0)continue;
            *g->text_width=0;
            o->sprite(o->user_data,add(*c->resource_images,r),add(*g->panel_x,0x28),row_y(c,y));
            int32_t amount=sub(c->required[r],c->delivered[r]);
            if(!single_units(r))amount=mul(amount,100);
            o->border_rect(o->user_data,0,c->buttons[row].rect,*g->focus==row+1,0,0);
            *g->text_width=0;
            if(amount!=0)number(c,amount,add(*g->panel_x,0x3c),row_y(c,y));
            else text(c,0xc7,2,add(*g->panel_x,0x3c),row_y(c,y));
            int entry=r;
            if(special(r)||((r==10||r==28)&&amount>1))entry=r+54;
            text(c,0x17,entry,add(add(*g->panel_x,*g->text_width),0x3c),row_y(c,y));
            int32_t stock=(int32_t)player(c)->resources_stored[r];
            *g->text_width=0;
            if(single_units(r))stock/=100;
            number(c,stock,add(*g->panel_x,0x12c),row_y(c,y));
            if(special(r))text(c,0xc7,stock==1?0x39:0x3a,add(add(*g->panel_x,*g->text_width),0x12c),row_y(c,y));
            else text(c,0xc7,1,add(add(*g->panel_x,*g->text_width),0x12c),row_y(c,y));
            ++row;y+=0x2a;
        }
    }
    o->inner_panel(o->user_data,add(*g->panel_x,0x26),add(*g->panel_y,0x11a),0x23,8,*g->origin_x,*g->origin_y);
    int row=5;
    for(int slot=0;slot<3;++slot){
        int def=c->goal_definitions[slot];
        if(def<=0)continue;
        MonumentLine m=monument_line(c,slot,row,&c->definitions[def]);
        int font=g->fonts[PHARAOH_FONT_HEADING]; /* captured once after progress and highlight */
        *g->text_width=0;*c->text_height=0;
        text_rect(c,m.message,row,font,8,8);
        if(m.percent<100){number_rect(c,m.percent,c->percent_suffix,row,font,8);text_rect(c,2,row,font,add(*g->text_width,8),8);}
        if(m.needed!=0)number_rect(c,m.needed/100,c->number_suffix,row,font,8);
        *g->text_width=0;
        if(m.detail!=0)text_rect(c,m.detail,row,font,8,0x18);
        if(m.needed!=0){
            number_rect(c,m.provided/100,c->number_suffix,row,font,0x18);
            /* Native compares raw supplied amount to 100, not its quotient. */
            text_rect(c,m.provided==100?0x39:0x3a,row,font,add(*g->text_width,8),0x18);
        }
        ++row;
    }
}
