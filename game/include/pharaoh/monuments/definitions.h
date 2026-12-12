#ifndef PHARAOH_MONUMENTS_DEFINITIONS_H
#define PHARAOH_MONUMENTS_DEFINITIONS_H

#include <stdint.h>

/* PharaohMonumentDefinition.kind and .subkind, from the native table at
   0x005D19C8 (stride 16) read against Pharaoh_Text.eng group 198, which
   names the definitions in order: kind 1 rows 1-20 are the pyramids by
   style (Bent, Mudbrick, Stepped, Pyramid, Mastaba, sizes in .size);
   kind 2 rows 21-37 are the other monuments, one subkind each apart from
   the two obelisks, the three mausoleums and the four royal burial
   tomb sizes. */
typedef enum PharaohMonumentKind {
    MonumentKindPyramid = 1,
    MonumentKindMonument = 2
} PharaohMonumentKind;

typedef enum PharaohPyramidStyle {
    PyramidStyleBent = 1,
    PyramidStyleMudbrick = 2,
    PyramidStyleStepped = 3,
    PyramidStylePyramid = 4,
    PyramidStyleMastaba = 5
} PharaohPyramidStyle;

typedef enum PharaohMonumentSubkind {
    MonumentSphinx = 1,
    MonumentObelisk = 2,
    MonumentSunTemple = 3,
    MonumentMausoleum = 4,
    MonumentPharosLighthouse = 5,
    MonumentAlexandriaLibrary = 6,
    MonumentCaesareum = 7,
    MonumentColossi = 8,
    MonumentTempleOfLuxor = 9,
    MonumentSmallRoyalTomb = 10,
    MonumentMediumRoyalTomb = 11,
    MonumentLargeRoyalTomb = 12,
    MonumentGrandRoyalTomb = 13,
    MonumentAbuSimbel = 14
} PharaohMonumentSubkind;

typedef struct PharaohMonumentDefinition {
    int16_t kind;
    int16_t subkind;
    int16_t size;
    int16_t resources[3];
    uint8_t unknown_0c[4];
} PharaohMonumentDefinition;

_Static_assert(sizeof(PharaohMonumentDefinition) == 0x10,
    "native monument-definition size changed");

extern PharaohMonumentDefinition pharaoh_monument_definitions[38];

uint8_t pharaoh_monument_definition_uses_resource(
    const PharaohMonumentDefinition *definitions,
    int32_t definition, int32_t resource);
int32_t pharaoh_scenario_monument_slot_obelisk_type(
    const PharaohMonumentDefinition *definitions,
    const int16_t *goal_definition_ids, int32_t slot);
uint8_t pharaoh_scenario_monument_slot_is_pyramid(
    const PharaohMonumentDefinition *definitions,
    const int16_t *goal_definition_ids, int32_t slot);
int32_t pharaoh_scenario_get_pyramid_style(
    const PharaohMonumentDefinition *definitions,
    const int16_t goal_definition_ids[3]);
int32_t pharaoh_scenario_get_extra_script_monument(
    const PharaohMonumentDefinition *definitions,
    const int16_t goal_definition_ids[2]);
int32_t pharaoh_scenario_get_mausoleum_size(
    const PharaohMonumentDefinition *definitions,
    const int16_t goal_definition_ids[2]);

#endif
