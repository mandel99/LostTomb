#ifndef PHARAOH_ADVISOR_PANELS_LIVE_H
#define PHARAOH_ADVISOR_PANELS_LIVE_H
#include "pharaoh/population/age_counts.h"
#include "pharaoh/runtime/native_leaf_queries.h"
#include "pharaoh/ui/ui_text_layout.h"
#include "pharaoh/ui/advisor_graphs_live.h"

typedef struct PharaohHistoryGraphLive {
    PharaohAdvisorGraphsLive *graph;
    const PharaohPopulationGraphContext *calendar;
    const PharaohPopulationHistory *const *histories;
    int32_t *text_width; /* 0x00E20778 */
    void *user;
    void (*year)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CCCB0 */
} PharaohHistoryGraphLive;
void pharaoh_advisor_population_history_live(const PharaohHistoryGraphLive *,int32_t,int32_t,int32_t); /* 00527360 */

typedef struct PharaohPoliticalPlayerView {
    const int32_t *title; /* 0x00EA5CBC, player 0 +0x444C */
    const int32_t *savings; /* 0x00EA5CC0, +0x4450 */
    const int32_t *field_4784; /* 0x00EA5FF4 */
    const int32_t *field_499c; /* 0x00EA620C */
    const int32_t *field_2c9c; /* 0x00EA450C */
    const int32_t *field_2c98; /* 0x00EA4508 */
} PharaohPoliticalPlayerView;
typedef struct PharaohPoliticalPanelLive {
    const int32_t *mode; /* 0x00F53F48 */
    const int32_t *player; /* 0x00EAAC28; the host passes 0 with a one-entry current-player view */
    const int32_t *x; /* 0x00F53F0C */
    const int32_t *y; /* 0x00F53F08 */
    const int32_t *origin_x; /* 0x00E38DA8 */
    const int32_t *origin_y; /* 0x00E38DA4 */
    const int32_t *focus; /* 0x007056C8 */
    const int32_t *title_font; /* 0x00F56FBC */
    const int32_t *body_font; /* 0x00F56F9C */
    int32_t *text_width; /* 0x00E20778 */
    const PharaohPoliticalPlayerView *player_views;
    const char *savings_suffix; /* 0x005E03EC */
    const char *empty_suffix; /* 0x0057C048 */
    void *user;
    void (*inner)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004D65B0 */
    void (*language)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D62F0 */
    void (*centered)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D6250 */
    void (*number)(void *,int32_t,char,const char *,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D6860 */
    void (*border)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004D63D0 */
    int32_t (*available)(void *,int32_t); /* 0x0044D500 */
} PharaohPoliticalPanelLive;
void pharaoh_advisor_political_controls_live(const PharaohPoliticalPanelLive *); /* 00524840 */
#endif
