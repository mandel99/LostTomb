#pragma once

#include <stdint.h>
#include "scenario/PlayerRecord.h"
#include "walker/WalkerRecord.h"

/* Argument-free native updates run by the 51 tick phases. */
typedef enum TickStep {
    TickStepExportKeep,        /* 0x00443330 */
    TickStepDebtBailout,       /* 0x004460B0 */
    TickStepRoadNetworks,      /* 0x00468860 */
    TickStepGranarySupply,     /* 0x0045E040 */
    TickStepFlagReset,         /* 0x00452150 */
    TickStepHighestIds,        /* 0x0045AA30 */
    TickStepHousesCovered,     /* 0x004558B0 */
    TickStepWarehouseStock,    /* 0x0045AAA0 */
    TickStepFood,               /* 0x0045D5D0 */
    TickStepWorkshopStock,     /* 0x0045E6C0 */
    TickStepDockWater,         /* 0x00457A40 */
    TickStepProduction,         /* 0x00455900 */
    TickStepVegetation,         /* 0x004860D0 */
    TickStepKingdomAccess,     /* 0x00457AF0 */
    TickStepHousingCapacity,   /* 0x00458440 */
    TickStepMigration,          /* 0x00458540 */
    TickStepOvercrowding,       /* 0x00459070 */
    TickStepLaborDemand,       /* 0x00459100 */
    TickStepUnemployment,       /* 0x00459350 */
    TickStepLaborShares,       /* 0x004595A0 */
    TickStepLaborAssign,       /* 0x00459670 */
    TickStepWaterLifts,        /* 0x004555D0 */
    TickStepWaterAccess,       /* 0x00455430 */
    TickStepWalkerGeneration,  /* 0x00462180 */
    TickStepTraders,            /* 0x00444C20 */
    TickStepMonuments,          /* 0x0046F200 */
    TickStepBuildingCounts,    /* 0x004677C0 */
    TickStepServiceCoverage,   /* 0x00468170 */
    TickStepMoneyValues,       /* 0x004684E0 */
    TickStepCultureDecay,      /* 0x00454E20 */
    TickStepHouseCulture,      /* 0x00454FA0 */
    TickStepDesirabilityBuildings, /* 0x0046A0C0 */
    TickStepDesirabilityTerrain,   /* 0x0046A140 */
    TickStepBuildingDesirability,  /* 0x004539E0 */
    TickStepHouseEvolve,       /* 0x004528B0 */
    TickStepLifecycle,          /* 0x004525F0 */
    TickStepBurningRuins,      /* 0x00469730 */
    TickStepFireDamage,        /* 0x00468B70 */
    TickStepCriminals,          /* 0x00469B90 */
    TickStepServiceDecay,      /* 0x0047E290 */
    TickStepResetCounters,     /* 0x0046A060 */
    TickStepTaxCollectorDecay,/* 0x004599A0 */
    TickStepEntertainment,      /* 0x004550E0 */
    TickStepRotatedImages,     /* 0x0046D840 */
    TickStepDay,                /* 0x00452370 */
    TickStepPyramids            /* 0x004F3890 */
} TickStep;

typedef struct TickPhaseOperations {
    void *userData;
    void (*step)(void *, TickStep step);
    void (*godsMood)(void *, int32_t flag);                                   /* 0x004E9890 */
    void (*armies)(void *, int32_t second);                                    /* 0x004B7790 */
    int32_t (*buildingGroup)(void *, int32_t value);                          /* 0x004C5120 */
    void (*closeSound)(void *, int32_t channel);                              /* 0x0055F561 on 0x00E92BF8 */
    void (*refreshWater)(void *, int32_t x1, int32_t y1, int32_t x2, int32_t y2, int32_t flags); /* 0x00475CC0 */
    void (*refreshMarshland)(void *, int32_t x1, int32_t y1, int32_t x2, int32_t y2); /* 0x004776F0 */
    void (*attachWalker)(void *, int32_t walker);                             /* 0x004B52F0 */
} TickPhaseOperations;

typedef struct TickPhaseContext {
    int32_t *tick;                       /* 0x0078D7CC, 0..50 */
    CityRecord *players;                    /* 0x00EA1870 */
    const uint32_t *currentPlayer;      /* 0x00EAAC28 */
    int32_t *phaseFlag;                 /* 0x00F53FD0 */
    int32_t *soundCountdowns[3];        /* 0x0078D79C, 0x0078D7A8, 0x0078D7A0 (needs 0x00E38DDA == 1) */
    const uint8_t *lastWarning;         /* 0x00E38DDA */
    int32_t *soundPlaying;              /* 0x00F55B94 */
    int32_t *sweepCountdown;            /* 0x0078D7B0 */
    const int32_t *sweepTotal;          /* 0x0078D7AC */
    const int32_t *mapWidth, *mapHeight; /* 0x00BCA2D0/0x00BCA2D4 */
    const WalkerRecord *walkers;              /* 0x00BCD5F8, stride 0x184 */
    uint8_t *redraw;                     /* 0x00E38DCA */
    int32_t *pyramidCountdown;          /* 0x0078D7A4 */
    uint8_t *pyramidActive;             /* 0x00EAAF5C */
} TickPhaseContext;

/* Complete typed C translation of Pharaoh.exe 0x00451C50: runs the update
   of the current tick phase (empty 0x0051F780 phases omitted), then the
   sound and map-sweep countdowns, advances the phase (day tick after 50)
   and runs the pyramid tick while active. */
void CityTickPhase(const TickPhaseContext *c, const TickPhaseOperations *o);
