#pragma once
#include "population/AgeCounts.h"
#include "runtime/NativeLeafQueries.h"
#include "ui/UiTextLayout.h"
#include "ui/AdvisorGraphsLive.h"

typedef struct HistoryGraphLive {
    AdvisorGraphsLive *graph;
    const PopulationGraphContext *calendar;
    const PopulationHistory *const *histories;
    int32_t *textWidth; /* 0x00E20778 */
    void *user;
    void (*year)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CCCB0 */
} HistoryGraphLive;
void AdvisorPopulationHistoryLive(const HistoryGraphLive *,int32_t,int32_t,int32_t); /* 00527360 */

typedef struct PoliticalPlayerView {
    const int32_t *title; /* 0x00EA5CBC, player 0 +0x444C */
    const int32_t *savings; /* 0x00EA5CC0, +0x4450 */
    const int32_t *festivalEventsCurrentYear; /* 0x00EA5FF4 */
    const int32_t *mansionPlaced; /* 0x00EA620C */
    const int32_t *rankClamped; /* 0x00EA450C */
    const int32_t *salary; /* 0x00EA4508 */
} PoliticalPlayerView;
typedef struct PoliticalPanelLive {
    const int32_t *mode; /* 0x00F53F48 */
    const int32_t *player; /* 0x00EAAC28; the host passes 0 with a one-entry current-player view */
    const int32_t *x; /* 0x00F53F0C */
    const int32_t *y; /* 0x00F53F08 */
    const int32_t *originX; /* 0x00E38DA8 */
    const int32_t *originY; /* 0x00E38DA4 */
    const int32_t *focus; /* 0x007056C8 */
    const int32_t *titleFont; /* 0x00F56FBC */
    const int32_t *bodyFont; /* 0x00F56F9C */
    int32_t *textWidth; /* 0x00E20778 */
    const PoliticalPlayerView *playerViews;
    const char *savingsSuffix; /* 0x005E03EC */
    const char *emptySuffix; /* 0x0057C048 */
    void *user;
    void (*inner)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004D65B0 */
    void (*language)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D62F0 */
    void (*centered)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D6250 */
    void (*number)(void *,int32_t,char,const char *,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D6860 */
    void (*border)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004D63D0 */
    int32_t (*available)(void *,int32_t); /* 0x0044D500 */
} PoliticalPanelLive;
void AdvisorPoliticalControlsLive(const PoliticalPanelLive *); /* 00524840 */
