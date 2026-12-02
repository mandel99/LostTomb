#ifndef PHARAOH_SCENARIO_SCENARIO_METADATA_H
#define PHARAOH_SCENARIO_SCENARIO_METADATA_H

#include <stddef.h>
#include <stdint.h>

/* Qualified fields in saved-scene metadata chunk 75. Unnamed bytes remain
 * serialized scenario data until their consumers establish a typed owner. */
typedef struct PharaohScenarioMetadata {
    uint8_t reserved_0000[0x28c];
    int16_t short_entry_x[4];
    int16_t short_entry_y[4];
    uint8_t reserved_029c[0x3e8 - 0x29c];
    int32_t wide_entry_x[4];
    int32_t wide_entry_y[4];
} PharaohScenarioMetadata;

_Static_assert(offsetof(PharaohScenarioMetadata, short_entry_x) == 0x28c &&
    offsetof(PharaohScenarioMetadata, short_entry_y) == 0x294 &&
    offsetof(PharaohScenarioMetadata, wide_entry_x) == 0x3e8 &&
    offsetof(PharaohScenarioMetadata, wide_entry_y) == 0x3f8,
    "native scenario entry point fields");

#endif
