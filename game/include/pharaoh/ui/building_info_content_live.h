#ifndef PHARAOH_UI_BUILDING_INFO_CONTENT_LIVE_H
#define PHARAOH_UI_BUILDING_INFO_CONTENT_LIVE_H

#include "pharaoh/ui/building_info_draw_live.h"
#include "pharaoh/building/occupancy_query.h"
#include "pharaoh/commerce/resource_supply.h"
#include "pharaoh/rendering/city_render.h"
#include "pharaoh/rendering/sprite_raw_blit.h"
#include "pharaoh/ui/building_info_init_support.h"
#include "pharaoh/ui/walker_portrait.h"
#include "pharaoh/commerce/trader_records.h"
#include "pharaoh/map/building_access_queries.h"
#include "pharaoh/population/house_economy.h"

typedef struct PharaohInfoPreviewContext {
    PharaohBuildingInfoLiveContext *ui;
    PharaohCityViewContext *view;
    PharaohCityRenderContext *render;
    const int32_t *grid_origin; /* 0x00BCA2D8 */
    const int32_t *panel_position_mode; /* 0x00F53F78 */
    int32_t *projected_x; /* 0x00D3B4E4, output */
    int32_t *projected_y; /* 0x00D3B4E0, output */
    const PharaohSpriteImageRecord *images; /* 0x010D69F8, stride 64 */
    const int32_t *image_count; /* 0x0126517C */
    const int32_t *menu_bar_images; /* 0x00F567E4 */
    const int32_t *capture_x; /* 0x0070E3E4 */
    const int32_t *capture_y; /* 0x0070E3E0 */
    int32_t *draw_x; /* 0x00D3B5E0 */
    int32_t *draw_y; /* 0x00D3B5DC */
    uint16_t *draw_width; /* 0x00D3B5BE, WORD store */
    uint16_t *draw_height; /* 0x00D3B5BC, WORD store */
    uint8_t *surface_pixels;
    const int32_t *surface_pitch; /* 0x00E38D94 */
    uint8_t *preview_base; /* pointer value stored in the native preview buffer global */
    const uint32_t *preview_offsets; /* 0x005F76E8, BYTE offsets */
} PharaohInfoPreviewContext;

/* Whole430E60,4FA330,4FA3C0. Render/view/viewport/clip/pass contexts share
 * the scene's real state. Each captured picture has48 rows of96 raw bytes. */
void pharaoh_info_render_selected_scene(PharaohCityRenderContext *,
    int32_t x,int32_t y,int32_t grid_origin,int32_t actor);
void pharaoh_info_prepare_walker_preview(const PharaohInfoPreviewContext *,
    int32_t grid,int32_t actor);
void pharaoh_info_prepare_walker_pictures(const PharaohInfoPreviewContext *);

typedef struct PharaohInfoContentDrawContext {
    const PharaohStorageInfoDrawContext *drawing;
    PharaohOccupancyState *occupancy; /* actual 0x00BCA350 child state */
    const PharaohInfoPreviewContext *previews;
} PharaohInfoContentDrawContext;

void pharaoh_info_draw_no_info(const PharaohInfoContentDrawContext *);
void pharaoh_info_draw_house_population(const PharaohInfoContentDrawContext *,int32_t y);
void pharaoh_info_draw_house_taxes(const PharaohInfoContentDrawContext *,int32_t y);
void pharaoh_info_draw_house_crime(const PharaohInfoContentDrawContext *,int32_t y);
void pharaoh_info_draw_farm_workers(const PharaohInfoContentDrawContext *,int32_t y);
void pharaoh_info_draw_mud_wall(const PharaohInfoContentDrawContext *);
void pharaoh_info_draw_brick_wall(const PharaohInfoContentDrawContext *);
void pharaoh_info_draw_strong_wall(const PharaohInfoContentDrawContext *);
void pharaoh_info_draw_statue(const PharaohInfoContentDrawContext *);
void pharaoh_info_draw_triumphal_arch(const PharaohInfoContentDrawContext *);
void pharaoh_info_draw_burning_ruin(const PharaohInfoContentDrawContext *);

typedef struct PharaohInfoWorstDesirabilityContext {
    PharaohBuildingInfoLiveContext *ui;
    const PharaohBuildingModelRecord *models; /* 0x00705EA4 */
    const int16_t *building_ids; /* 0x00B4E6FC */
    const int32_t *map_width; /* 0x00BCA2D0 */
    const int32_t *map_height; /* 0x00BCA2D4 */
    const int32_t *grid_origin; /* 0x00BCA2D8 */
    int32_t *worst_desirability_building; /* 0x00EADCD4, alias window.worst_desirability_building */
    int32_t *worst_desirability_score; /* 0x00EADCD8, alias window.worst_desirability_score */
    int32_t *distance_x; /* 0x00D3B4FC */
    int32_t *distance_y; /* 0x00D3B4F8 */
} PharaohInfoWorstDesirabilityContext;
void pharaoh_info_house_find_worst_desirability(const PharaohInfoWorstDesirabilityContext *);

typedef struct PharaohInfoEmpireCulture {
    int32_t reserved,luxury_name;
} PharaohInfoEmpireCulture;
typedef struct PharaohInfoHouseTradeContext {
    const PharaohEmpireSupplyContext *supply;
    const PharaohInfoEmpireCulture *cultures; /* 0x005D2A38, stride 8 */
    const int32_t *luxury_industry_count; /* 0x0078D728 */
    const int16_t *luxury_import_status; /* EA40BC + selected player*49D8 */
} PharaohInfoHouseTradeContext;
/* Whole50E3C0. Caller-owned16DWORD counters are read/updated, not cleared.
 * Original culture names must map into these16 slots after subtracting38. */
int32_t pharaoh_info_house_trade_goods(const PharaohInfoHouseTradeContext *,
    int32_t counts[16],int32_t imports);

typedef struct PharaohInfoWalkerContentContext {
    const PharaohInfoContentDrawContext *content;
    const PharaohInfoWalkerPortraitCodeContext *portrait_codes;
    const PharaohClimatePreyRecord *portrait_scripts; /* 0x005E4C20, 48-byte script rows */
    const PharaohWalkerPortraitImages *portrait_images;
    const PharaohBitmapFont *font_name;
    const int32_t *font_name_id; /* 0x00F56FBC */
    const PharaohEmpireSupplyContext *supply;
    const PharaohTraderRecord *traders; /* 0x0077AF00, stride 88 */
    const uint8_t *classical_names; /* 0x00E39088 */
    PharaohImageButtonDrawState *image_buttons;
} PharaohInfoWalkerContentContext;

/* Whole4FAB20. All saved fields are read from the actual388-byte walker,
 * 264-byte building,144-byte formation,106-byte city and88-byte trader pools.
 * UI width shares the real text cursor; button drawing uses real sprite data. */
void pharaoh_info_draw_walker(const PharaohInfoWalkerContentContext *,int32_t walker);
void pharaoh_info_draw_walker_list(const PharaohInfoWalkerContentContext *);

typedef struct PharaohInfoTerrainContentContext {
    const PharaohInfoWalkerContentContext *walkers;
    const PharaohInfoWalkerSelectionVoiceContext *selection_voice;
} PharaohInfoTerrainContentContext;
void pharaoh_info_draw_terrain(const PharaohInfoTerrainContentContext *);

typedef struct PharaohInfoHouseContentContext {
    const PharaohInfoWalkerContentContext *walkers;
    const PharaohHouseEconomyRecord *houses; /* 0x007999D8, alias of the building pool */
    const PharaohHouseModel *models; /* 0x0070CDCC */
    const PharaohRoadAccessMap *roads;
    const PharaohInfoHouseTradeContext *trade;
    const uint8_t *list_or,*comma,*close_parenthesis; /* 0x005F7E74/5E0400/5F7E78 */
} PharaohInfoHouseContentContext;
void pharaoh_info_draw_vacant_lot(const PharaohInfoHouseContentContext *);
void pharaoh_info_draw_house(const PharaohInfoHouseContentContext *);

#endif
