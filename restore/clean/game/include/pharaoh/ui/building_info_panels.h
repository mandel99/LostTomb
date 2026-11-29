#ifndef PHARAOH_UI_BUILDING_INFO_PANELS_H
#define PHARAOH_UI_BUILDING_INFO_PANELS_H
#include <stddef.h>
#include <stdint.h>

enum PharaohBuildingInfoCommandKind {
    PHARAOH_INFO_PANEL, PHARAOH_INFO_TITLE, PHARAOH_INFO_HINT,
    PHARAOH_INFO_INNER_PANEL, PHARAOH_INFO_ICON, PHARAOH_INFO_TEXT,
    PHARAOH_INFO_NUMBER, PHARAOH_INFO_AMOUNT, PHARAOH_INFO_WALKER_PICTURE,
    PHARAOH_INFO_ORDER_ROW, PHARAOH_INFO_INVENTORY, PHARAOH_INFO_EVOLVE
};
typedef struct PharaohBuildingInfoCommand {
    enum PharaohBuildingInfoCommandKind kind;
    int32_t group, text, value, x, y;
} PharaohBuildingInfoCommand;
typedef struct PharaohInfoBuilding {
    int32_t id,type,subtype,x,y,size,num_workers,houses_covered,labor_category;
    int32_t population,population_room,tax_coverage,tax_income,sentiment;
    int32_t sick,sick_months,evolve_text,food_types;
    const int32_t *inventory;
} PharaohInfoBuilding;
typedef struct PharaohInfoWalker {
    int32_t id,type,resource_id,formation_id,building_id;
} PharaohInfoWalker;
typedef struct PharaohBuildingInfoContext {
    int32_t mode, mode_none, mode_terrain, mode_legion, mode_building;
    int32_t mode_transport, mode_warship, right_released;
    int32_t focus_primary, focus_secondary, walker_drawn;
    int32_t width_blocks,height_blocks,selected_walker,walker_count;
    const int32_t *walker_ids;
    const PharaohInfoBuilding *building;
    const PharaohInfoWalker *walkers;
    size_t walker_capacity;
    int32_t city_population;
    const int32_t *labor_allocated;
    const int32_t *crime_thresholds; size_t crime_threshold_count;
    int32_t model_laborers, sick_disease, sick_frogs;
    int32_t closest_road;
    int32_t (*handle_window_buttons)(void *);
    void (*handle_right_click)(void *);
    void (*handle_walker_list)(void *);
    void (*handle_building_buttons)(void *);
    void (*draw_terrain_foreground)(void *);
    void (*draw_legion_foreground)(void *);
    void (*draw_building_foreground)(void *);
    void (*button_row)(void *,int32_t,int32_t *);
    void (*draw_walker_class)(void *,const PharaohInfoWalker *);
    void (*draw_house_inventory)(void *,const PharaohInfoBuilding *);
    void (*draw_house_evolve)(void *,const PharaohInfoBuilding *);
    void (*emit)(void *,const PharaohBuildingInfoCommand *);
    void *user_data;
} PharaohBuildingInfoContext;

typedef struct PharaohTradeCity {
    uint8_t in_use,trading,sells_luxury,has_limit;
    int32_t luxury_slot;
} PharaohTradeCity;
typedef struct PharaohHouseTradeContext {
    const PharaohTradeCity *cities; size_t city_count;
    int32_t can_produce_gems, luxury_industry_count, imports_luxury;
} PharaohHouseTradeContext;

void pharaoh_building_info_draw_foreground(PharaohBuildingInfoContext *);
void pharaoh_building_info_handle_input(PharaohBuildingInfoContext *);
void pharaoh_building_info_draw_no_info(PharaohBuildingInfoContext *);
void pharaoh_building_info_draw_walker_list(PharaohBuildingInfoContext *);
void pharaoh_building_info_draw_walker_info(PharaohBuildingInfoContext *,int32_t);
void pharaoh_house_draw_population(PharaohBuildingInfoContext *,int32_t);
void pharaoh_house_draw_taxes(PharaohBuildingInfoContext *,int32_t);
void pharaoh_house_draw_crime(PharaohBuildingInfoContext *,int32_t);
void pharaoh_house_draw_vacant_lot(PharaohBuildingInfoContext *);
void pharaoh_building_draw_farm_workers(PharaohBuildingInfoContext *,int32_t,int32_t);
void pharaoh_building_draw_employment(PharaohBuildingInfoContext *,int32_t,int32_t);
int32_t pharaoh_house_trade_goods(const PharaohHouseTradeContext *,int32_t *,int32_t);
void pharaoh_house_draw(PharaohBuildingInfoContext *);
#endif
