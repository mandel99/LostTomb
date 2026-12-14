#pragma once
#include "ui/WindowDrawOperations.h"
#include "population/FoodSupplyQuery.h"
#include "events/EventQueries.h"
#include "ui/MessageTokens.h"
#include "simulation/FloodSimulation.h"
#include "scenario/PlayerRecord.h"

typedef struct CitySummaryButton {
    int16_t rect[4];
    uint8_t inputFields[20];
} CitySummaryButton;
_Static_assert(sizeof(CitySummaryButton)==28,"native rect stride");
typedef struct CitySummaryLive {
    const WindowGlobals *g;
    const WindowDrawOperations *draw;
    const CityRecord *players; /* 0x00EA1870 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const int32_t *portraitImage; /* 0x00F5681C */
    const int32_t *rowImage; /* 0x00F5690C */
    const CitySummaryButton *rows; /* 0x005C5878, 13 records */
    const int32_t *scenarioFlag; /* 0x00784BBC */
    const FoodSupplyQueryContext *food;
    ScenarioEvent *events; /* 0x00785D74 */
    const int32_t *eventCount; /* 0x00785D70 */
    const MessageTokenContext *messages;
    const FloodplainSettings *flood; /* 0x00D38360 */
    const int32_t *floodMonth; /* 0x00D38360 */
    const int32_t *floodPhase; /* 0x00D386D0 */
    const BuildingTypeRecord *buildings;
    const int32_t *osirisComplexId;
    const int16_t *osirisComplexCount;
    const char *numberSuffix; /* 0x0057C048 */
    const char *percentSuffix; /* 0x005E03FC */
    const char *moneySuffix; /* 0x005F89CC */
    void (*numberRect)(void *,int32_t,int32_t,const char *,const int16_t *,int32_t,int32_t,int32_t,int32_t); /* 0x004CD290 */
    /* Native IDIV faults have no normal return. Bind a nonreturning fault adapter.
       If the adapter returns, this C routine aborts drawing immediately. */
    void (*divideFault)(void *);
    void (*multiline)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D6160, advice 0x00538050 */
} CitySummaryLive;
void CitySummaryDrawLive(const CitySummaryLive *c); /* 0052C570 */
struct RequestListOperations;
/* 0x00538050 (window 0x4F background): advice for summary row `row` (D3B198). Stores the
   advisor index at *advisorCell (player+0x4768) and, when menuFlags (6FDC88) enables it,
   draws that advisor's button advisorButtons[index] (table 5F78F0). Draws nothing for a
   negative entry. Returns 0 only when divideFault stopped it. */
int32_t CitySummaryAdviceLive(const CitySummaryLive *c,
    const struct RequestListOperations *requests,int32_t row,int32_t *advisorCell,
    const uint8_t *menuFlags,ImageButtonRecord *const *advisorButtons);
