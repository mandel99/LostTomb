#ifndef PHARAOH_SIMULATION_TICK_PHASES_H
#define PHARAOH_SIMULATION_TICK_PHASES_H

#include <stdint.h>

/* Argument-free native updates run by the 51 tick phases. */
typedef enum PharaohTickStep {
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
} PharaohTickStep;

typedef struct PharaohTickPhaseOperations {
    void *user_data;
    void (*step)(void *, PharaohTickStep step);
    void (*gods_mood)(void *, int32_t flag);                                   /* 0x004E9890 */
    void (*armies)(void *, int32_t second);                                    /* 0x004B7790 */
    int32_t (*building_group)(void *, int32_t value);                          /* 0x004C5120 */
    void (*close_sound)(void *, int32_t channel);                              /* 0x0055F561 on 0x00E92BF8 */
    void (*refresh_water)(void *, int32_t x1, int32_t y1, int32_t x2, int32_t y2, int32_t flags); /* 0x00475CC0 */
    void (*refresh_marshland)(void *, int32_t x1, int32_t y1, int32_t x2, int32_t y2); /* 0x004776F0 */
    void (*attach_walker)(void *, int32_t walker);                             /* 0x004B52F0 */
} PharaohTickPhaseOperations;

typedef struct PharaohTickPhaseContext {
    int32_t *tick;                       /* 0x0078D7CC, 0..50 */
    uint8_t *players;                    /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *current_player;      /* 0x00EAAC28 */
    int32_t *phase_flag;                 /* 0x00F53FD0 */
    int32_t *sound_countdowns[3];        /* 0x0078D79C, 0x0078D7A8, 0x0078D7A0 (needs 0x00E38DDA == 1) */
    const uint8_t *last_warning;         /* 0x00E38DDA */
    int32_t *sound_playing;              /* 0x00F55B94 */
    int32_t *sweep_countdown;            /* 0x0078D7B0 */
    const int32_t *sweep_total;          /* 0x0078D7AC */
    const int32_t *map_width, *map_height; /* 0x00BCA2D0/0x00BCA2D4 */
    const uint8_t *walkers;              /* 0x00BCD5F8, stride 0x184 */
    uint8_t *redraw;                     /* 0x00E38DCA */
    int32_t *pyramid_countdown;          /* 0x0078D7A4 */
    uint8_t *pyramid_active;             /* 0x00EAAF5C */
} PharaohTickPhaseContext;

/* Complete typed C translation of Pharaoh.exe 0x00451C50: runs the update
   of the current tick phase (empty 0x0051F780 phases omitted), then the
   sound and map-sweep countdowns, advances the phase (day tick after 50)
   and runs the pyramid tick while active. */
void pharaoh_city_tick_phase(const PharaohTickPhaseContext *c, const PharaohTickPhaseOperations *o);

#endif
