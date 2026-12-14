#pragma once

#include "map/BuildingAccessQueries.h"
#include "events/EventQueries.h"
#include "military/LegionOrders.h"

typedef struct IndexedChainNode {
    struct IndexedChainNode *next;
    uint32_t reserved04;
    int32_t key;
} IndexedChainNode;

/* Native540570 returns the actual node in EAX. Its unused stack slot is omitted. */
IndexedChainNode *IndexedChainFind(IndexedChainNode *node,int32_t minimum);

uint8_t WalkerGroupStatusNonnegative(const WalkerQueryRecord *walkers,
    const NativeLegionRecord *formations,int32_t id);
uint32_t TradeShipAssignmentInvalid(const WalkerQueryRecord *walkers,
    const BuildingTypeRecord *buildings,int32_t id);
uint8_t BuildingOverlayAllows(const BuildingTypeRecord *buildings,
    const volatile uint32_t *mode,const int32_t *const *typeLists,int32_t id);

typedef struct DeferredEventFilter {
    const volatile int32_t *minimumIndex,*eventCount; /* 0x005D9A40 0x00785D70 */
    const volatile ScenarioEvent *events; /* 0x00785D74 */
    const volatile uint8_t *phase; /* 0x0078A634 invasion search flag */
} DeferredEventFilter;

uint8_t EventDeferredAllows(const DeferredEventFilter *context,int32_t index);

/* View starts EA3E30; actual player stride49D8, signed age WORDs start+4. */
typedef struct PopulationLeafPlayer {
    int32_t recordedMonths;
    int16_t peopleAtAge[100];
    uint8_t reserved0cc[0x49d8-0xcc];
} PopulationLeafPlayer;

typedef struct PopulationGraphDatesContext {
    int32_t endYear,endMonth,startYear,startMonth; /* EA1800..0C */
} PopulationGraphDatesContext;

typedef struct PopulationGraphContext {
    const volatile PopulationLeafPlayer *players; /* 0x00EA3E30 */
    const volatile uint32_t *currentPlayer;
    const volatile int16_t *scenarioStartYear; /* 0x007848D8 */
    const volatile int32_t *currentYear;        /* 0x0078D7BC */
    const volatile int32_t *currentMonth;       /* 0x0078D7C0 */
    volatile PopulationGraphDatesContext *dates; /* 0x00EA1800 */
} PopulationGraphContext;

void PopulationRemoveFromDecade(volatile PopulationLeafPlayer *players,
    int32_t player,int32_t decade,int32_t count);
void PopulationGraphDates(const PopulationGraphContext *context,int32_t distance);
void PyramidEntryRoadCoordinates(const SpecialEntryMap *map,
    int32_t id,volatile int32_t *x,volatile int32_t *y);
