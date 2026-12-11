#include "pharaoh/rendering/minimap_metric_bindings.h"
#include "pharaoh/core/percentage_scale.h"
#include "pharaoh/rendering/overlay_metrics.h"

#include <string.h>

static int32_t enabled(const PharaohMinimapMetricBindings *c,int mode,int slot)
{ return *c->service_enabled[mode][slot]; }

/* Overlay 4 calls 0x00434400 (the oracle total 0x00705C78 is never written). */
static int32_t religion(void *data,int32_t id)
{
    PharaohMinimapMetricBindings *c=data;const PharaohBuildingTypeRecord *b=&c->native->buildings[id];
    const PharaohOverlayBuilding o={.type=b->building_type,.house_size=b->house_size,
        .num_gods=(uint8_t)b->house_god_count};
    return pharaoh_overlay_religion_height(c->tile_metrics,&o);
}
static int32_t fire_risk(void *d,int32_t id){PharaohMinimapMetricBindings*c=d;return pharaoh_minimap_fire_risk_height(c->native,id);}
static int32_t damage_risk(void *d,int32_t id){PharaohMinimapMetricBindings*c=d;return pharaoh_minimap_damage_risk_height(c->native,id);}
/* Overlay 10 calls 0x00433E80 with the house crime risk +0xE4. */
static int32_t crime(void *data,int32_t id)
{
    PharaohMinimapMetricBindings *c=data;const PharaohBuildingTypeRecord *b=&c->native->buildings[id];
    const PharaohOverlayBuilding o={.type=b->building_type,.house_size=b->house_size,.crime_risk=b->native_e4};
    return pharaoh_overlay_crime_height(&o);
}
/* Overlay 11 calls 0x00433ED0 over the venue kinds 30..37 and 226. */
static int32_t entertainment(void *data,int32_t id)
{
    PharaohMinimapMetricBindings *c=data;const PharaohBuildingTypeRecord *b=&c->native->buildings[id];
    const PharaohOverlayBuilding o={.type=b->building_type,.house_size=b->house_size,
        .entertainment=b->house_entertainment};
    int32_t venues[9];
    for(int32_t k=0;k<8;++k) venues[k]=(int32_t)c->active_counts[30+k];
    venues[8]=(int32_t)c->active_counts[226];
    return pharaoh_overlay_entertainment_height(&o,
        (int32_t)c->native->map_image[*c->native->current_map_cell],
        c->native->active_sprite_image,venues);
}
static int32_t service12(void*d,int32_t id){PharaohMinimapMetricBindings*c=d;return pharaoh_building_service_need_004340e0(c->native->buildings,id,enabled(c,12,0),enabled(c,12,1));}
static int32_t service13(void*d,int32_t id){PharaohMinimapMetricBindings*c=d;return pharaoh_building_service_need_00434150(c->native->buildings,id,enabled(c,13,0),enabled(c,13,1),enabled(c,13,2));}
static int32_t service14(void*d,int32_t id){PharaohMinimapMetricBindings*c=d;return pharaoh_building_service_need_004341d0(c->native->buildings,id,enabled(c,14,0),enabled(c,14,1),enabled(c,14,2));}
static int32_t service15(void*d,int32_t id){PharaohMinimapMetricBindings*c=d;return pharaoh_building_service_need_00434250(c->native->buildings,id,enabled(c,15,0),enabled(c,15,1));}
static int32_t service16(void*d,int32_t id){PharaohMinimapMetricBindings*c=d;return pharaoh_building_service_need_00434250(c->native->buildings,id,enabled(c,16,0),enabled(c,16,1));}
static int32_t service17(void*d,int32_t id){PharaohMinimapMetricBindings*c=d;return pharaoh_building_service_status_00434060(c->native->buildings,id,enabled(c,17,0),enabled(c,17,1));}
#define ONE(name,mode,fn) static int32_t name(void*d,int32_t id){PharaohMinimapMetricBindings*c=d;return fn(c->native->buildings,id,enabled(c,mode,0));}
ONE(service18,18,pharaoh_building_service_need_00434510)
ONE(service19,19,pharaoh_building_service_need_00434570)
ONE(service21,21,pharaoh_building_service_need_004345d0)
ONE(service22,22,pharaoh_building_service_need_00434630)
ONE(service23,23,pharaoh_building_service_need_00434690)
ONE(service24,24,pharaoh_building_service_need_004346f0)
ONE(service45,45,pharaoh_building_service_need_004343a0)
ONE(service50,50,pharaoh_building_service_need_00434750)
static int32_t tax(void*d,int32_t id){PharaohMinimapMetricBindings*c=d;return pharaoh_minimap_tax_income_height(c->native,id);}
static int32_t food(void*data,int32_t id)
{PharaohMinimapMetricBindings*c=data;return pharaoh_overlay_food_stock_height(c->native->buildings,c->house_models,id,*c->food_supply_available);}
static int32_t fertility(void*d,int32_t tile){PharaohMinimapMetricBindings*c=d;return pharaoh_overlay_fertility_height(c->tile_metrics,tile);}
static int32_t desirability(void*d,int32_t tile){PharaohMinimapMetricBindings*c=d;return pharaoh_overlay_desirability_height(c->tile_metrics,tile);}
/* Overlay 29 calls 0x00434A10. */
static int32_t labor(void *data,int32_t id)
{
    PharaohMinimapMetricBindings *c=data;const PharaohBuildingTypeRecord *b=&c->native->buildings[id];
    const PharaohOverlayBuilding o={.house_size=b->house_size,.houses_covered=b->houses_covered};
    return pharaoh_overlay_labor_height(&o);
}
static int32_t one(void*d,int32_t id){(void)d;(void)id;return 1;}
static int32_t missing(void*d,int32_t id){PharaohMinimapMetricBindings*c=d;return pharaoh_minimap_storage_delivery_missing(c->native,id);}
/* Overlay 43 calls 0x00433E00, which reads the house risk +0xFC, and
   overlay 48 calls 0x00433E40 with +0xE8, as their columns 0x2B/0x30 do.
   The record names of these two risks still follow the health update. */
static int32_t malaria(void *data,int32_t id)
{
    PharaohMinimapMetricBindings *c=data;const PharaohBuildingTypeRecord *b=&c->native->buildings[id];
    const PharaohOverlayBuilding o={.house_size=b->house_size,.malaria_risk=b->house_plague_risk};
    return pharaoh_overlay_malaria_height(&o);
}
static int32_t disease(void *data,int32_t id)
{
    PharaohMinimapMetricBindings *c=data;const PharaohBuildingTypeRecord *b=&c->native->buildings[id];
    const PharaohOverlayBuilding o={.house_size=b->house_size,.plague_risk=b->house_malaria_risk};
    return pharaoh_overlay_disease_height(&o);
}
static int32_t listed(void*data,int32_t id){PharaohMinimapMetricBindings*c=data;return pharaoh_building_type_in_list(c->native->buildings,id,c->overlay_type_list);}
static int32_t terrain_damage(void*d,int32_t tile){PharaohMinimapMetricBindings*c=d;return pharaoh_overlay_damage_terrain_height(c->damage_terrain,tile);}
static int32_t resource(void*d,int32_t id,int32_t kind,int32_t slot){PharaohMinimapMetricBindings*c=d;return pharaoh_minimap_resource_height(c->native,id,kind,slot);}

void pharaoh_minimap_bind_native_metrics(PharaohMinimapBuilding *b,PharaohMinimapMetricBindings*c)
{
    b->metric_user_data=c;b->height[4]=religion;b->height[8]=fire_risk;b->height[9]=damage_risk;
    b->height[10]=crime;b->height[11]=entertainment;b->height[12]=service12;b->height[13]=service13;
    b->height[14]=service14;b->height[15]=service15;b->height[16]=service16;b->height[17]=service17;
    b->height[18]=service18;b->height[19]=service19;b->height[21]=service21;b->height[22]=service22;
    b->height[23]=service23;b->height[24]=service24;b->height[25]=tax;b->height[26]=food;
    b->height[27]=fertility;b->height[28]=desirability;b->height[29]=labor;b->height[30]=one;
    b->height[31]=missing;b->height[43]=malaria;b->height[45]=service45;b->height[48]=disease;
    b->height[49]=listed;b->height[50]=service50;b->terrain_damage=terrain_damage;b->resource_height=resource;
}
