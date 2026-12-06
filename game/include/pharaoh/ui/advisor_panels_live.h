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
    int32_t *text_width;
    void *user;
    void (*year)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t);
} PharaohHistoryGraphLive;
void pharaoh_advisor_population_history_live(const PharaohHistoryGraphLive *,int32_t,int32_t,int32_t); /* 00527360 */

typedef struct PharaohPoliticalPlayerView {
    const int32_t *title,*savings,*field_4784,*field_499c,*field_2c9c,*field_2c98;
} PharaohPoliticalPlayerView;
typedef struct PharaohPoliticalPanelLive {
    const int32_t *mode,*player,*x,*y,*origin_x,*origin_y,*focus,*title_font,*body_font;
    int32_t *text_width;
    const PharaohPoliticalPlayerView *players;
    const char *savings_suffix,*empty_suffix;
    void *user;
    void (*inner)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t);
    void (*language)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t);
    void (*centered)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t);
    void (*number)(void *,int32_t,char,const char *,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t);
    void (*border)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t);
    int32_t (*available)(void *,int32_t);
} PharaohPoliticalPanelLive;
void pharaoh_advisor_political_controls_live(const PharaohPoliticalPanelLive *); /* 00524840 */
#endif
