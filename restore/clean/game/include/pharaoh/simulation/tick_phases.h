#ifndef PHARAOH_SIMULATION_TICK_PHASES_H
#define PHARAOH_SIMULATION_TICK_PHASES_H

#include <stdint.h>

/* Argument-free native updates run by the 51 tick phases. */
typedef enum PharaohTickStep {
    PHARAOH_TICK_EXPORT_KEEP,        /* 0x00443330 */
    PHARAOH_TICK_DEBT_BAILOUT,       /* 0x004460B0 */
    PHARAOH_TICK_ROAD_NETWORKS,      /* 0x00468860 */
    PHARAOH_TICK_GRANARY_SUPPLY,     /* 0x0045E040 */
    PHARAOH_TICK_FLAG_RESET,         /* 0x00452150 */
    PHARAOH_TICK_HIGHEST_IDS,        /* 0x0045AA30 */
    PHARAOH_TICK_HOUSES_COVERED,     /* 0x004558B0 */
    PHARAOH_TICK_WAREHOUSE_STOCK,    /* 0x0045AAA0 */
    PHARAOH_TICK_FOOD,               /* 0x0045D5D0 */
    PHARAOH_TICK_WORKSHOP_STOCK,     /* 0x0045E6C0 */
    PHARAOH_TICK_DOCK_WATER,         /* 0x00457A40 */
    PHARAOH_TICK_PRODUCTION,         /* 0x00455900 */
    PHARAOH_TICK_VEGETATION,         /* 0x004860D0 */
    PHARAOH_TICK_KINGDOM_ACCESS,     /* 0x00457AF0 */
    PHARAOH_TICK_HOUSING_CAPACITY,   /* 0x00458440 */
    PHARAOH_TICK_MIGRATION,          /* 0x00458540 */
    PHARAOH_TICK_OVERCROWDING,       /* 0x00459070 */
    PHARAOH_TICK_LABOR_DEMAND,       /* 0x00459100 */
    PHARAOH_TICK_UNEMPLOYMENT,       /* 0x00459350 */
    PHARAOH_TICK_LABOR_SHARES,       /* 0x004595A0 */
    PHARAOH_TICK_LABOR_ASSIGN,       /* 0x00459670 */
    PHARAOH_TICK_WATER_LIFTS,        /* 0x004555D0 */
    PHARAOH_TICK_WATER_ACCESS,       /* 0x00455430 */
    PHARAOH_TICK_WALKER_GENERATION,  /* 0x00462180 */
    PHARAOH_TICK_TRADERS,            /* 0x00444C20 */
    PHARAOH_TICK_MONUMENTS,          /* 0x0046F200 */
    PHARAOH_TICK_BUILDING_COUNTS,    /* 0x004677C0 */
    PHARAOH_TICK_SERVICE_COVERAGE,   /* 0x00468170 */
    PHARAOH_TICK_MONEY_VALUES,       /* 0x004684E0 */
    PHARAOH_TICK_CULTURE_DECAY,      /* 0x00454E20 */
    PHARAOH_TICK_HOUSE_CULTURE,      /* 0x00454FA0 */
    PHARAOH_TICK_DESIRABILITY_BUILDINGS, /* 0x0046A0C0 */
    PHARAOH_TICK_DESIRABILITY_TERRAIN,   /* 0x0046A140 */
    PHARAOH_TICK_BUILDING_DESIRABILITY,  /* 0x004539E0 */
    PHARAOH_TICK_HOUSE_EVOLVE,       /* 0x004528B0 */
    PHARAOH_TICK_LIFECYCLE,          /* 0x004525F0 */
    PHARAOH_TICK_BURNING_RUINS,      /* 0x00469730 */
    PHARAOH_TICK_FIRE_DAMAGE,        /* 0x00468B70 */
    PHARAOH_TICK_CRIMINALS,          /* 0x00469B90 */
    PHARAOH_TICK_SERVICE_DECAY,      /* 0x0047E290 */
    PHARAOH_TICK_RESET_COUNTERS,     /* 0x0046A060 */
    PHARAOH_TICK_TAX_COLLECTOR_DECAY,/* 0x004599A0 */
    PHARAOH_TICK_ENTERTAINMENT,      /* 0x004550E0 */
    PHARAOH_TICK_ROTATED_IMAGES,     /* 0x0046D840 */
    PHARAOH_TICK_DAY,                /* 0x00452370 */
    PHARAOH_TICK_PYRAMIDS            /* 0x004F3890 */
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
