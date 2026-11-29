#ifndef PHARAOH_RELIGION_BUILDING_TYPES_H
#define PHARAOH_RELIGION_BUILDING_TYPES_H

#include <stdint.h>

typedef struct PharaohBuildingTypeRecord PharaohBuildingTypeRecord;
typedef struct PharaohWorkshopInputState PharaohWorkshopInputState;
typedef struct PharaohCrtRandom PharaohCrtRandom;

typedef enum PharaohGodBuildingKind {
    PHARAOH_GOD_BUILDING_TEMPLE = 0,
    PHARAOH_GOD_BUILDING_TEMPLE_COMPLEX = 1,
    PHARAOH_GOD_BUILDING_SHRINE = 2
} PharaohGodBuildingKind;

typedef struct PharaohGodState {
    uint8_t target_mood[5];
    uint8_t mood[5];
    uint8_t wrath_bolts[5];
    uint8_t happy_bolts[5];
    uint8_t extra_state1[5];
    uint8_t extra_state2[5];
    uint8_t extra_state3[5];
    int32_t months_since_festival[5];
    int16_t ra_trade_bonus_months;
    int16_t ra_trade_penalty_months;
    int16_t ra_trade_minor_penalty_months;
    int32_t ra_exports_bonus_months;
    int32_t ra_no_traders_months;
    int32_t gods_angry_message_delay;
} PharaohGodState;

/* Original address 0x004C06E0. */
int32_t pharaoh_religion_building_type_for_god(
    int32_t god, PharaohGodBuildingKind kind);
void pharaoh_city_gods_init(PharaohGodState *state);
int32_t pharaoh_city_god_with_status(
    const int16_t statuses[5], int32_t status);
uint32_t pharaoh_city_gods_select_angriest(
    const int16_t active[5], const int8_t wrath[5], const int8_t mood[5],
    int32_t *selected_god);
int32_t pharaoh_city_gods_compare_house_levels(
    const PharaohBuildingTypeRecord *buildings,
    const int32_t *first_building_id,
    const int32_t *second_building_id);
int32_t pharaoh_ptah_minor_blessing(
    PharaohBuildingTypeRecord *buildings,
    const int32_t *building_count_total,
    const int32_t *building_count_industry_active,
    PharaohCrtRandom *random,
    PharaohWorkshopInputState *workshop_state);

#endif
