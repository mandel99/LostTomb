#ifndef PHARAOH_SCENARIO_SCENARIO_METADATA_H
#define PHARAOH_SCENARIO_SCENARIO_METADATA_H

#include <stddef.h>
#include <stdint.h>

/* Qualified fields in saved-scene metadata chunk 75. Unnamed bytes remain
 * serialized scenario data until their consumers establish a typed owner. */
typedef struct PharaohScenarioMetadata {
    uint8_t reserved_0000[0x288];
    int16_t kingdom_fixed;
    uint8_t reserved_28a[2];
    int16_t short_entry_x[4];
    int16_t short_entry_y[4];
    uint8_t reserved_029c[0x34c - 0x29c];
    int32_t rating_goals[4],house_goal,house_level; /* 00784C34 houses wanted of level 00784C38 */
    uint8_t rating_goal_enabled[4];
    uint8_t reserved_368[0x380 - 0x368];
    int32_t population_goal_enabled,population_goal;
    uint8_t reserved_388[0x3c0 - 0x388];
    int32_t rating_milestone_years[3];
    uint8_t reserved_3cc[0x3e8 - 0x3cc];
    int32_t wide_entry_x[4];
    int32_t wide_entry_y[4];
    uint8_t reserved_0408[0x508 - 0x408];
    int16_t goal_definition_ids[3];
    uint8_t reserved_50e[0x514 - 0x50e];
    int32_t monument_required_amounts[36];
    int32_t monument_stored_amounts[36];
} PharaohScenarioMetadata;

_Static_assert(offsetof(PharaohScenarioMetadata, short_entry_x) == 0x28c &&
    offsetof(PharaohScenarioMetadata, short_entry_y) == 0x294 &&
    offsetof(PharaohScenarioMetadata, wide_entry_x) == 0x3e8 &&
    offsetof(PharaohScenarioMetadata, wide_entry_y) == 0x3f8 &&
    offsetof(PharaohScenarioMetadata, rating_goals) == 0x34c &&
    offsetof(PharaohScenarioMetadata, monument_required_amounts) == 0x514 &&
    offsetof(PharaohScenarioMetadata, monument_stored_amounts) == 0x5a4,
    "native scenario entry point fields");

#endif
