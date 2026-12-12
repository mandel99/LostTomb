#ifndef PHARAOH_TOOLTIP_OVERLAY_LIVE_H
#define PHARAOH_TOOLTIP_OVERLAY_LIVE_H
#include "pharaoh/building/type_queries.h"
#include "pharaoh/commerce/resource_supply.h"
#include "pharaoh/runtime/text_loading.h"
#include <stdint.h>
/* All pointers refer to shared live state. Native-valid grid, overlay, building,
   model and player indices and sufficient composed-text storage are required. */
typedef struct PharaohTooltipOverlayRule {uint8_t house_mode,needs_building,needs_fertility;} PharaohTooltipOverlayRule;
_Static_assert(sizeof(PharaohTooltipOverlayRule)==3,"overlay rule stride");
typedef struct PharaohTooltipOverlayLive {
    const int32_t *mode,*suppress_flood,*selected_tile,*overlay; /* 0x00E38EAC,0x00605A3C,0x00BCA2C4,0x00E94E0C */
    const uint8_t *right_down,*window; /* 0x00E38DF4,0x00E38DDA */
    const uint32_t *terrain; /* 0x00AF598C */
    const int16_t *building_grid; /* 0x00B4E6FC */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const PharaohTooltipOverlayRule *rules; /* 0x005E0350, writable native table */
    const uint8_t *fertility; /* 0x00A5D4CC */
    const int8_t *desirability; /* 0x00AC2D4C */
    const PharaohHouseModel *house_models; /* 0x0070CDCC */
    const PharaohEmpireSupplyContext *supply;
    const PharaohEmpireCityRecord *cities;
    const PharaohEmpireTradeAmounts *limits;
    const uint8_t *players; /* 0x00EA1870, stride 49D8 */
    const int32_t *current_player; /* 0x00EAAC28 */
    PharaohTextSelection *selection; /* 0x00E20764, current 0x00E20768 */
    char *integer_text; /* 0x00E34238, 256 bytes */
    char *composed; /* 0x00D3A4C0 */
    const int32_t *anchor_x,*anchor_y,*anchor_aux; /* 0x00D3B13C,0x00D3B138,0x00D3B130 */
    int32_t *panel_x,*panel_y,*panel_aux,*panel_reset,*panel_tile,*panel_window,*text_id,*panel_kind; /* 0x00D3A6B8/B4/BC/E0/DC/C4/E4/C0 */
    uint8_t *redraw; /* 0x00E38DCA */
    void *user_data;
    void (*goods)(void *,int32_t building,int32_t resource,int32_t index,int32_t *len); /* 4CA3D0 */
    void (*disease)(void *,int32_t building); /* 4CA6D0 */
    void (*malaria)(void *,int32_t building); /* 4CA600 */
    uint8_t (*problems)(void *,int32_t building); /* 4CA770 */
} PharaohTooltipOverlayLive;
/* Native 0x005E0350: one rule per overlay 0..51. */
extern const PharaohTooltipOverlayRule pharaoh_tooltip_overlay_rules[52];
int32_t pharaoh_tooltip_handle_overlay_live(const PharaohTooltipOverlayLive *c); /* 004C9750 */
#endif
